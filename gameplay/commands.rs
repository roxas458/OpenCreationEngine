// SPDX-License-Identifier: GPL-3.0-or-later
//! Developer console commands. No unsupported dialogue conditions are treated as true.
use bevy::prelude::*;
use crate::{config::EngineConfig,console::{AppConsoleExt,ConsoleCommand},
    oce_catalog::Catalog,oce_events::{Events,Triggers},papyrus_plugin::PapyrusHostResource};
use std::collections::BTreeSet;
#[derive(Resource,Default)]
struct Seeded(BTreeSet<u32>);
fn id(s:&str)->Result<u32,String>{
    let s=s.strip_prefix("0x").or_else(||s.strip_prefix("0X")).unwrap_or(s);
    u32::from_str_radix(s,16).map_err(|_|"expected hexadecimal FormID".into())
}
fn catalog(w:&World)->Result<Catalog,String>{
    let config=w.get_resource::<EngineConfig>().ok_or("no world loaded")?;
    Catalog::open(&config.assets_dir.join("skyrim_world.db"))
}
fn cmd(name:&'static str,usage:&'static str,help:&'static str,handler:crate::console::CommandHandler)->ConsoleCommand{
    ConsoleCommand{name,short:None,usage,help,handler}
}
pub fn register(app:&mut App){
    app.init_resource::<Seeded>()
        .add_console_command(cmd("OceRecords","OceRecords TYPE [AFTER_HEX]","list up to 32 original record IDs",Box::new(|w,a|{
            let (kind,after)=match a{[k]=>(*k,0),[k,n]=>(*k,id(n)?),_=>return Err("expected TYPE [AFTER_HEX]".into())};
            Ok(catalog(w)?.list(kind,after)?.iter().map(|n|format!("{n:08X}")).collect::<Vec<_>>().join(" "))
        })))
        .add_console_command(cmd("OceRecord","OceRecord FORM_HEX","inspect quest, dialogue or AI record metadata",Box::new(|w,a|{
            let [n]=a else{return Err("expected FORM_HEX".into())};
            let rec=catalog(w)?.record(id(n)?)?;
            let mut out=format!("{} {}",rec.kind,rec.editor());
            match rec.kind.as_str(){
                "QUST"=>out.push_str(&format!("\nstages: {:?}",rec.stages()?)),
                "DIAL"=>out.push_str(&format!("\nquest: {:X?}",rec.links(b"QNAM")?)),
                "INFO"=>out.push_str(&format!("\ntopic: {:X?} speaker: {:X?} conditions: {}\nMetadata only: response eligibility and fragments not evaluated.",rec.links(b"TPIC")?,rec.links(b"ANAM")?,rec.fields(b"CTDA").count())),
                "NPC_"=>out.push_str(&format!("\nexplicit packages: {:X?} (not executed)",rec.links(b"PKID")?)),
                "PACK"=>out.push_str(&format!("\nPKDT bytes: {:?}; conditions: {} (not evaluated)",rec.fields(b"PKDT").next(),rec.fields(b"CTDA").count())),
                _=>{}
            }
            Ok(out)
        })))
        .add_console_command(cmd("OceQuestStart","OceQuestStart QUST_HEX","diagnostic manual quest start using shared Papyrus state",Box::new(|w,a|{
            let [n]=a else{return Err("expected QUST_HEX".into())};
            let q=id(n)?;if catalog(w)?.record(q)?.kind!="QUST"{return Err("not a quest".into())}
            let report={
                let mut h=w.get_non_send_resource_mut::<PapyrusHostResource>().ok_or("Papyrus unavailable")?;
                h.0.world().quests.entry(q).or_default().running=true;
                h.0.attach_quest(q)
            };
            w.resource_mut::<Events>().note(format!("quest {q:08X} manual start"));
            Ok(format!("quest {q:08X} running; attached={} skipped={}; no automatic stage fragments",report.attached.len(),report.skipped.len()))
        })))
        .add_console_command(cmd("OceQuestStage","OceQuestStage QUST_HEX STAGE","set a defined stage on a running diagnostic quest",Box::new(|w,a|{
            let [q,s]=a else{return Err("expected QUST_HEX STAGE".into())};
            let q=id(q)?;let s:u16=s.parse().map_err(|_|"invalid stage")?;
            if !catalog(w)?.record(q)?.stages()?.contains(&s){return Err("stage not defined".into())}
            {
                let h=w.get_non_send_resource::<PapyrusHostResource>().ok_or("Papyrus unavailable")?;
                let mut state=h.0.world();let entry=state.quests.get_mut(&q).filter(|x|x.running).ok_or("quest not running")?;
                entry.stage=i64::from(s);entry.stages_done.insert(i64::from(s));
            }
            w.resource_mut::<Events>().note(format!("quest {q:08X} manual stage {s}"));
            Ok(format!("stage {s} recorded; conditions/fragments not executed"))
        })))
        .add_console_command(cmd("OceQuestState","OceQuestState QUST_HEX","read the same quest state Papyrus uses",Box::new(|w,a|{
            let [n]=a else{return Err("expected QUST_HEX".into())};let q=id(n)?;
            let h=w.get_non_send_resource::<PapyrusHostResource>().ok_or("Papyrus unavailable")?;
            let state=h.0.world();Ok(format!("{:?}",state.quests.get(&q)))
        })))
        .add_console_command(cmd("OceSeedInventory","OceSeedInventory REF_HEX","initialize direct authored items once, no leveled lists",Box::new(|w,a|{
            let [n]=a else{return Err("expected REF_HEX".into())};let r=id(n)?;
            if w.resource::<Seeded>().0.contains(&r){return Err("inventory already seeded".into())}
            let items=catalog(w)?.inventory(r)?;
            {
                let h=w.get_non_send_resource::<PapyrusHostResource>().ok_or("Papyrus unavailable")?;
                let mut state=h.0.world();
                // Do not overwrite or duplicate inventory already modified by a script.
                if state.items.keys().any(|(owner,_)|*owner==r){return Err("inventory already modified".into())}
                for (&item,&count) in &items{state.items.insert((r,item),count);}
            }
            w.resource_mut::<Seeded>().0.insert(r);
            w.resource_mut::<Events>().note(format!("inventory {r:08X} seeded {} item types",items.len()));
            Ok(format!("seeded {} item types",items.len()))
        })))
        .add_console_command(cmd("OceInventory","OceInventory REF_HEX","show shared Papyrus inventory counts",Box::new(|w,a|{
            let [n]=a else{return Err("expected REF_HEX".into())};let r=id(n)?;
            let h=w.get_non_send_resource::<PapyrusHostResource>().ok_or("Papyrus unavailable")?;
            let state=h.0.world();let mut rows:Vec<_>=state.items.iter().filter(|((owner,_),_)|*owner==r).map(|((_,item),count)|(*item,*count)).collect();rows.sort_unstable();
            Ok(rows.into_iter().take(64).map(|(i,n)|format!("{i:08X}: {n}")).collect::<Vec<_>>().join("\n"))
        })))
        .add_console_command(cmd("OceTrigger","OceTrigger REF_HEX RADIUS","register an experimental proximity trigger on a scripted reference",Box::new(|w,a|{
            let [n,r]=a else{return Err("expected REF_HEX RADIUS".into())};let n=id(n)?;let radius:f32=r.parse().map_err(|_|"invalid radius")?;
            let c=catalog(w)?;c.reference_base(n)?;
            w.resource_mut::<Triggers>().register(n,radius)?;
            Ok("trigger registered; fires only while a scripted target is resident".into())
        })))
        .add_console_command(cmd("OceEvents","OceEvents","show last 16 gameplay events",Box::new(|w,a|{
            if !a.is_empty(){return Err("no arguments expected".into())}
            let e=w.resource::<Events>();Ok(format!("dropped={}\n{}",e.dropped,e.recent()))
        })));
}
