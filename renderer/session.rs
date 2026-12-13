// SPDX-License-Identifier: GPL-3.0-or-later
//! Versioned, synchronous C ABI. Rapier/Bevy own simulation; the host observes.
#[path = "profiles.rs"]
mod profiles;
use crate::{config::{ConfigAction, EngineConfig}, physics::{MoveMode,PlayerBody},
    streaming::{ActiveSpace,RenderOrigin}, world::components::{StreamingCamera,CELL_SIZE}};
use bevy::prelude::*;
use std::{ffi::{c_char,c_void,CStr}, panic::{catch_unwind,AssertUnwindSafe}, sync::atomic::{AtomicBool,Ordering}};
use color_eyre::eyre::{Result,ensure,bail};
const ABI:u32=2;
static STARTED:AtomicBool=AtomicBool::new(false);
#[repr(C)]
#[derive(Clone,Copy,Debug)]
pub struct Snapshot {
    pub version:u32, pub size:u32, pub world:u32, pub interior:u32,
    pub sequence:u64, pub flags:u32, pub reserved:u32,
    pub player:[f64;3],pub camera:[f64;3],
}
pub type NavCallback=unsafe extern "C" fn(*mut c_void,u32,i32,i32,*const f32,*const f32,*mut f32,u32)->u32;
pub type Callback=unsafe extern "C" fn(*mut c_void,*const Snapshot);
#[derive(Resource)]
pub struct Observer {
    callback:Callback,
    pub(crate) navigation:Option<NavCallback>,
    // Address is carried on the main schedule. Never dereferenced by Rust.
    pub(crate) user:usize,
    sequence:u64,
}
fn position(v:Vec3,origin:IVec2,interior:bool)->[f64;3]{
    let (x,z)=if interior {(0.0,0.0)}else{(f64::from(origin.x)*f64::from(CELL_SIZE),-f64::from(origin.y)*f64::from(CELL_SIZE))};
    [f64::from(v.x)+x,f64::from(v.y),f64::from(v.z)+z]
}
// NonSend access pins FFI calls to Bevy's main thread.
pub struct HostThread(pub std::rc::Rc<()>);
pub(crate) fn publish_snapshot(
    _thread:NonSend<HostThread>,
    mut observer:ResMut<Observer>, config:Res<EngineConfig>,
    active:Option<Res<ActiveSpace>>, origin:Option<Res<RenderOrigin>>,
    mode:Option<Res<MoveMode>>,
    bodies:Query<&Transform,(With<PlayerBody>,Without<StreamingCamera>)>,
    cameras:Query<&Transform,With<StreamingCamera>>,
){
    let Ok(camera)=cameras.single() else{return};
    let Some(origin)=origin else{return};
    let interior=active.as_ref().and_then(|a|a.interior).unwrap_or(0);
    let world=active.as_ref().map_or(config.worldspace_id,|a|a.exterior_worldspace(config.worldspace_id));
    let body=bodies.single().ok();
    let walking=mode.as_deref()==Some(&MoveMode::Walk);
    let valid_body=walking&&body.is_some();
    let cam=position(camera.translation,origin.0,interior!=0);
    let player=if valid_body {position(body.unwrap().translation,origin.0,interior!=0)}else{cam};
    if !player.iter().chain(cam.iter()).all(|n|n.is_finite()){return}
    let Some(sequence)=observer.sequence.checked_add(1) else{return};
    observer.sequence=sequence;
    let snapshot=Snapshot{version:ABI,size:std::mem::size_of::<Snapshot>() as u32,world,interior,sequence,
        flags:u32::from(valid_body)| (u32::from(walking)<<1),reserved:0,player,camera:cam};
    // SAFETY: the host guarantees callback and context stay alive until run returns.
    unsafe{(observer.callback)(observer.user as *mut c_void,&snapshot);}
}
#[unsafe(no_mangle)]
pub extern "C" fn oce_runtime_abi()->u32{ABI}
unsafe fn read_args(argc:u32,argv:*const *const c_char)->Result<Vec<String>>{
    ensure!(argc==5&&!argv.is_null(),"expected five arguments");
    let raw=unsafe{std::slice::from_raw_parts(argv,argc as usize)};
    raw.iter().map(|&ptr|{
        ensure!(!ptr.is_null(),"null argument");
        Ok(unsafe{CStr::from_ptr(ptr)}.to_str()?.to_owned())
    }).collect()
}
fn run(args:Vec<String>,callback:Callback,navigation:Option<NavCallback>,user:usize)->Result<()>{
    let path=std::path::Path::new(&args[0]).canonicalize()?;
    ensure!(path.join("skyrim_world.db").is_file(),"world database missing");
    let world:u32=args[1].parse()?;
    let x:i32=args[2].parse()?;
    let y:i32=args[3].parse()?;
    ensure!(world!=0&&(-32768..=32767).contains(&x)&&(-32768..=32767).contains(&y),"invalid cell");
    let profile=profiles::Profile::parse(&args[4])?;
    let mut args=profiles::options(path.to_str().ok_or_else(||color_eyre::eyre::eyre!("invalid UTF-8 pack path"))?,world,x,y,profile);
    args.push("--papyrus-scripts".to_owned());
    let ConfigAction::Run(config)=EngineConfig::from_args(args)? else{bail!("expected interactive run")};
    // Winit event loops are generally one-shot; never retry inside this process.
    ensure!(!STARTED.swap(true,Ordering::AcqRel),"runtime already started; restart process");
    color_eyre::install()?;
    crate::app::run_with_oce_observer(*config,Some(Observer{callback,navigation,user,sequence:0}))
}
/// # Safety
/// argv must contain argc readable NUL-terminated UTF-8 strings. Callback must
/// not unwind, block indefinitely or retain the snapshot pointer. The callback
/// and user context remain valid until this synchronous main-thread call ends.
#[unsafe(no_mangle)]
pub unsafe extern "C" fn oce_runtime_run(argc:u32,argv:*const *const c_char,callback:Option<Callback>,navigation:Option<NavCallback>,user:*mut c_void)->i32{
    let Some(callback)=callback else{return 2};
    match catch_unwind(AssertUnwindSafe(||{
        let args=unsafe{read_args(argc,argv)}?;
        run(args,callback,navigation,user as usize)
    })){
        Ok(Ok(()))=>0,
        Ok(Err(e))=>{eprintln!("OCE runtime: {e:?}");1},
        Err(_)=>{eprintln!("OCE runtime panicked");3}
    }
}
#[cfg(test)]
mod tests{
    use super::*;
    #[test]fn layout_and_rebase(){
        assert_eq!(std::mem::size_of::<Snapshot>(),80);
        assert_eq!(position(Vec3::new(1.,2.,3.),IVec2::new(2,-3),false),[8193.,2.,12291.]);
        assert_eq!(position(Vec3::new(4097.,2.,3.),IVec2::new(1,-3),false),[8193.,2.,12291.]);
        assert_eq!(position(Vec3::new(1.,2.,3.),IVec2::new(2,-3),true),[1.,2.,3.]);
    }
}
