// SPDX-License-Identifier: GPL-3.0-or-later
//! Bounded, opt-in local walking prototype. No cross-cell travel or authored AI packages.
use bevy::prelude::*;
use bevy_rapier3d::prelude::*;
use crate::{actor_drive::ActorDrive, actors::Actor, config::EngineConfig,
    movement_speeds::ActorMovementSpeeds, oce_session::{Observer,HostThread},
    physics::{CursorCapture,GROUP_PLAYER,GROUP_WORLD},
    streaming::{ActiveSpace, PendingAssetProfile, TerrainCollider},
    world::components::{ExteriorCellGrid,FormId,StreamingCamera}};
#[derive(Component,Default)]
pub struct Patrol{
    home:Option<Vec3>,route:Vec<Vec3>,index:usize,wait:f32,returning:bool,
}
#[derive(Resource,Default)]
struct Enabled(bool);
pub struct PatrolPlugin;
impl Plugin for PatrolPlugin{
    fn build(&self,app:&mut App){
        app.init_resource::<Enabled>()
            .add_systems(Update,toggle.run_if(crate::console::console_closed))
            .add_systems(FixedUpdate,walk_patrol.before(PhysicsSet::SyncBackend));
    }
}
fn toggle(keys:Res<ButtonInput<KeyCode>>,capture:Option<Res<CursorCapture>>,mut on:ResMut<Enabled>){
    if capture.as_deref()==Some(&CursorCapture::Captured)&&keys.just_pressed(KeyCode::F7){
        on.0=!on.0;info!("OCE experimental NPC patrol: {}",on.0);
    }
}
fn request(observer:&Observer,world:u32,grid:IVec2,start:Vec3,goal:Vec3)->Vec<Vec3>{
    let Some(callback)=observer.navigation else{return Vec::new()};
    let a=start.to_array();let b=goal.to_array();let mut points=[[0.0f32;3];64];
    // Host contract: synchronous call, buffers only valid for this call.
    let n=unsafe{callback(observer.user as *mut std::ffi::c_void,world,grid.x,grid.y,a.as_ptr(),b.as_ptr(),points.as_mut_ptr().cast(),64)};
    if !(2..=64).contains(&n){return Vec::new()}
    let result:Vec<_>=points[..n as usize].iter().map(|p|Vec3::from_array(*p)).collect();
    if result.iter().any(|v|!v.is_finite()||v.x<0.||v.x>4096.||v.z>0.||v.z< -4096.){return Vec::new()}
    result
}
fn walk_patrol(
    _thread:NonSend<HostThread>,
    time:Res<Time<Fixed>>,on:Res<Enabled>,observer:Option<Res<Observer>>,
    config:Res<EngineConfig>,active:Option<Res<ActiveSpace>>,
    context:ReadRapierContext,terrain:Query<(),With<TerrainCollider>>,
    roots:Query<(&ExteriorCellGrid,&Transform),(Without<Actor>,Without<StreamingCamera>)>,
    cameras:Query<&Transform,(With<StreamingCamera>,Without<Actor>)>,
    mut actors:Query<(Entity,&FormId,&ChildOf,&ActorMovementSpeeds,&mut Patrol,&mut ActorDrive,&mut Transform),
        (With<Actor>,Without<PendingAssetProfile>,Without<crate::papyrus_plugin::ScriptDisabled>,Without<StreamingCamera>,Without<ExteriorCellGrid>)>,
){
    let dt=time.delta_secs().clamp(0.,0.05);
    let observer=observer.as_deref();
    let interior=active.as_ref().is_some_and(|a|a.interior.is_some());
    let world=active.as_ref().map_or(config.worldspace_id,|a|a.exterior_worldspace(config.worldspace_id));
    let physics=context.single().ok();
    let camera=cameras.single().ok();
    // Bound planning to one query per tick and active movers to eight.
    let mut planned=false;let mut moving=0;
    for (entity,id,parent,speeds,mut patrol,mut drive,mut t) in &mut actors{
        drive.speed=0.;
        let (Some(observer),Some(physics),Some(camera),Ok((grid,root)))=(observer,physics.as_ref(),camera,roots.get(parent.parent())) else{continue};
        if !on.0||interior||observer.navigation.is_none()||dt<=0.||moving>=8||
           (root.translation+t.translation-camera.translation).length_squared()>3072.*3072.{continue}
        moving+=1;
        if patrol.home.is_none(){patrol.home=Some(t.translation);}
        if patrol.wait>0.{patrol.wait=(patrol.wait-dt).max(0.);continue}
        if patrol.index>=patrol.route.len(){
            if planned{continue}
            planned=true;
            let home=patrol.home.unwrap_or(t.translation);
            // Deterministic short outward leg and return, within original cell.
            let angle=(id.0%360) as f32 * std::f32::consts::PI/180.;
            let mut goal=if patrol.returning{home}else{home+Vec3::new(angle.cos()*256.,0.,angle.sin()*256.)};
            goal.x=goal.x.clamp(96.,4000.);goal.z=goal.z.clamp(-4000.,-96.);
            patrol.route=request(observer,world,grid.0,t.translation,goal);
            patrol.index=1;
            if patrol.route.len()<2{patrol.wait=1.;patrol.route.clear();continue}
            patrol.returning=!patrol.returning;
        }
        let target=patrol.route[patrol.index];
        let delta=Vec3::new(target.x-t.translation.x,0.,target.z-t.translation.z);
        let distance=delta.length();
        if distance<6.{
            patrol.index+=1;
            if patrol.index>=patrol.route.len(){patrol.wait=2.;}
            continue;
        }
        if !speeds.walk.is_finite()||speeds.walk<=0.{continue}
        let speed=speeds.walk.min(160.);
        if !speed.is_finite()||speed<=0.{continue}
        let direction=delta/distance;let step=(speed*dt).min(distance);
        let current=root.translation+t.translation;
        // Conservative obstacle ray plus terrain-only support ray; not a capsule sweep.
        let obstacle=QueryFilter::default().groups(CollisionGroups::new(GROUP_PLAYER,GROUP_WORLD))
            .exclude_rigid_body(entity).exclude_collider(entity);
        if physics.cast_ray(current+Vec3::Y*56.,direction,step+36.,true,obstacle).is_some(){
            patrol.route.clear();patrol.wait=3.;continue
        }
        let next=current+direction*step;
        let ground=|e|terrain.contains(e);
        let Some((_,hit))=physics.cast_ray(next+Vec3::Y*80.,Vec3::NEG_Y,160.,true,
            QueryFilter::default().predicate(&ground)) else{
            patrol.route.clear();patrol.wait=3.;continue
        };
        let ground_y=next.y+80.-hit;
        if (ground_y-current.y).abs()>24.{patrol.route.clear();patrol.wait=3.;continue}
        t.translation+=direction*step;
        t.translation.y=ground_y-root.translation.y;
        t.rotation=Quat::from_rotation_y((-direction.x).atan2(-direction.z));
        drive.speed=step/dt;
    }
}
