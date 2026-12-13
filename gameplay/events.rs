// SPDX-License-Identifier: GPL-3.0-or-later
use bevy::prelude::*;
use std::collections::{VecDeque,BTreeMap};
use crate::{papyrus_host::{PapyrusHost,EventArg,PLAYER_REFERENCE},papyrus_plugin::{PapyrusHostResource,ScriptDisabled,ScriptedReference},
    physics::{MoveMode,PlayerBody},world::components::FormId};
#[derive(Clone,Copy,Debug,PartialEq,Eq)]
pub enum Kind{Activate,Enter,Leave}
impl Kind{
    fn name(self)->&'static str{match self{Self::Activate=>"OnActivate",Self::Enter=>"OnTriggerEnter",Self::Leave=>"OnTriggerLeave"}}
}
#[derive(Clone,Copy,Debug)]
pub struct Event{pub target:u32,pub kind:Kind}
#[derive(Resource,Default)]
pub struct Events{pending:VecDeque<Event>,history:VecDeque<String>,pub dropped:u64}
impl Events{
    pub fn push(&mut self,event:Event)->bool{
        if self.pending.len()>=128{self.dropped=self.dropped.saturating_add(1);return false}
        self.pending.push_back(event);true
    }
    pub fn note(&mut self,text:String){
        if self.history.len()==128{self.history.pop_front();}
        self.history.push_back(text);
    }
    pub fn recent(&self)->String{self.history.iter().rev().take(16).cloned().collect::<Vec<_>>().join("\n")}
    pub fn dispatch(&mut self,host:&PapyrusHost){
        for _ in 0..32{
            let Some(e)=self.pending.pop_front()else{break};
            let handled=host.send_to_form(e.target,e.kind.name(),&[EventArg::Reference(PLAYER_REFERENCE)]);
            self.note(format!("{:08X} {} handled={handled}",e.target,e.kind.name()));
        }
    }
}
#[derive(Default)]
struct Trigger{radius:f32,resident:Option<Entity>,inside:bool}
#[derive(Resource,Default)]
pub struct Triggers(BTreeMap<u32,Trigger>);
impl Triggers{
    pub fn register(&mut self,id:u32,radius:f32)->Result<(),String>{
        if id==0||!radius.is_finite()||!(16.0..=512.0).contains(&radius){return Err("radius must be 16..512 Creation units".into())}
        if !self.0.contains_key(&id)&&self.0.len()>=32{return Err("trigger limit reached".into())}
        self.0.insert(id,Trigger{radius,..default()});Ok(())
    }
}
pub(crate) fn sample_triggers(
    mut triggers:ResMut<Triggers>,mut bus:ResMut<Events>,time:Res<Time<Virtual>>,
    mode:Option<Res<MoveMode>>,crossing:Option<Res<crate::door_crossing::DoorCrossing>>,
    hold:Option<Res<crate::physics::WalkSpawnHold>>,
    player:Query<&Transform,With<PlayerBody>>,
    targets:Query<(Entity,&FormId,&GlobalTransform),(With<ScriptedReference>,Without<ScriptDisabled>)>,
){
    if time.is_paused()||mode.as_deref()!=Some(&MoveMode::Walk)||crossing.is_some_and(|c|c.is_active())||hold.is_some_and(|h|h.is_active()){return}
    let Ok(player)=player.single()else{return};
    if !player.translation.is_finite(){return}
    for (&id,trigger) in &mut triggers.0{
        let mut candidates=targets.iter().filter(|(_,form,_)|form.0==id);
        let Some((entity,_,transform))=candidates.next()else{trigger.resident=None;trigger.inside=false;continue};
        if candidates.next().is_some(){continue}
        if trigger.resident!=Some(entity){trigger.resident=Some(entity);trigger.inside=false;}
        let d=transform.translation().distance(player.translation);
        if !d.is_finite(){continue}
        let inside=if trigger.inside{d<=trigger.radius+8.0}else{d<=trigger.radius};
        if inside!=trigger.inside&&bus.push(Event{target:id,kind:if inside{Kind::Enter}else{Kind::Leave}}){trigger.inside=inside;}
    }
}
pub(crate) fn dispatch(mut events:ResMut<Events>,host:NonSend<PapyrusHostResource>,
    time:Res<Time<Virtual>>, crossing:Option<Res<crate::door_crossing::DoorCrossing>>,
    targets:Query<&FormId,(With<ScriptedReference>,Without<ScriptDisabled>)>){
    // A queued event cannot activate an unloaded or disabled reference.
    if time.is_paused()||crossing.is_some_and(|c|c.is_active()){
        events.dropped=events.dropped.saturating_add(events.pending.len() as u64);
        events.pending.clear();return;
    }
    let before=events.pending.len();
    let resident:std::collections::HashSet<_>=targets.iter().map(|id|id.0).collect();
    events.pending.retain(|e|resident.contains(&e.target));
    events.dropped=events.dropped.saturating_add((before-events.pending.len()) as u64);
    events.dispatch(&host.0);
}
#[cfg(test)]
mod tests{
    use super::*;
    #[test]fn bounded_queue(){
        let mut e=Events::default();
        for _ in 0..128{assert!(e.push(Event{target:1,kind:Kind::Activate}));}
        assert!(!e.push(Event{target:1,kind:Kind::Enter}));assert_eq!(e.dropped,1);
        for i in 0..200{e.note(i.to_string());}
        assert_eq!(e.history.len(),128);
    }
    #[test]fn trigger_limits(){
        let mut t=Triggers::default();
        assert!(t.register(0,20.).is_err());
        assert!(t.register(1,f32::NAN).is_err());
        assert!(t.register(1,20.).is_ok());
    }
}
