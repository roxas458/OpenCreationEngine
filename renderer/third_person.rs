// SPDX-License-Identifier: GPL-3.0-or-later
//! Experimental shoulder-free follow camera. No player visual is spawned yet.
use bevy::prelude::*;
use bevy_rapier3d::prelude::*;
use crate::{physics::{CursorCapture,MoveMode,PlayerBody,WalkSpawnHold,GROUP_PLAYER,GROUP_WORLD},
    world::components::StreamingCamera};
#[derive(Resource,Default)]
pub struct ThirdPerson(pub bool);
pub(crate) fn update_view(
    console:Option<Res<crate::console::ConsoleState>>,
    menu:Option<Res<crate::settings_ui::SettingsMenuState>>,
    keys:Res<ButtonInput<KeyCode>>,capture:Res<CursorCapture>,mode:Res<MoveMode>,
    mut third:ResMut<ThirdPerson>,hold:Option<Res<WalkSpawnHold>>,
    crossing:Option<Res<crate::door_crossing::DoorCrossing>>,
    context:ReadRapierContext,
    players:Query<Entity,With<PlayerBody>>,
    mut cameras:Query<&mut Transform,(With<StreamingCamera>,Without<PlayerBody>)>,
){
    if console.is_some_and(|s|s.open||s.closing||s.capture_suppressed) || menu.is_some_and(|s|s.blocks_gameplay()) || *mode!=MoveMode::Walk || hold.is_some_and(|h|h.is_active()) ||
       crossing.is_some_and(|c|c.is_active()) || keys.pressed(KeyCode::KeyE) ||
       keys.pressed(KeyCode::KeyV) {
        third.0=false;return;
    }
    // Existing interactions depend on the first-person ray. E returns to that view.
    if *capture==CursorCapture::Captured&&keys.just_pressed(KeyCode::F6){third.0=!third.0;}
    if !third.0{return}
    let (Ok(mut view),Ok(player),Ok(physics))=(cameras.single_mut(),players.single(),context.single()) else{return};
    // Start from the first-person view set by the immediately preceding system.
    let backward=-*view.forward();
    let desired=220.0;
    let filter=QueryFilter::default().groups(CollisionGroups::new(GROUP_PLAYER,GROUP_WORLD))
        .exclude_rigid_body(player);
    if !view.translation.is_finite()||!backward.is_finite(){third.0=false;return}
    let distance=physics.cast_ray(view.translation,backward,desired,true,filter)
        .map_or(desired,|(_,d)|(d-12.0).clamp(0.0,desired));
    view.translation+=backward*distance;
}
