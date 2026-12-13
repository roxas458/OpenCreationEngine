// SPDX-License-Identifier: GPL-3.0-or-later
#include <Jolt/Jolt.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/BroadPhase/BroadPhaseLayerInterfaceTable.h>
#include <Jolt/Physics/Collision/BroadPhase/ObjectVsBroadPhaseLayerFilterTable.h>
#include <Jolt/Physics/Collision/ObjectLayerPairFilterTable.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include "oce/runtime.hpp"
#include <stdexcept>
#include <mutex>
namespace oce {
namespace {
std::mutex lifecycle;
struct JoltContext {
    std::unique_lock<std::mutex> lock{lifecycle,std::try_to_lock};
    JoltContext() {
        if(!lock.owns_lock()) throw std::runtime_error("Only one physics world currently supported");
        JPH::RegisterDefaultAllocator();
        JPH::Factory::sInstance=new JPH::Factory();
        JPH::RegisterTypes();
    }
    ~JoltContext(){JPH::UnregisterTypes();delete JPH::Factory::sInstance;JPH::Factory::sInstance=nullptr;}
};
}
struct Physics::Impl {
    JoltContext context;
    JPH::TempAllocatorImpl allocator{10*1024*1024};
    JPH::JobSystemThreadPool jobs{JPH::cMaxPhysicsJobs,JPH::cMaxPhysicsBarriers,1};
    JPH::BroadPhaseLayerInterfaceTable layers{2,2};
    JPH::ObjectLayerPairFilterTable pairs{2};
    std::unique_ptr<JPH::ObjectVsBroadPhaseLayerFilterTable> broad;
    JPH::PhysicsSystem system;
    JPH::BodyID ground,ball;
    Impl(){
        using namespace JPH;
        layers.MapObjectToBroadPhaseLayer(0,BroadPhaseLayer(0));
        layers.MapObjectToBroadPhaseLayer(1,BroadPhaseLayer(1));
        pairs.EnableCollision(0,1);pairs.EnableCollision(1,1);
        broad=std::make_unique<ObjectVsBroadPhaseLayerFilterTable>(layers,2,pairs,2);
        system.Init(64,0,128,128,layers,*broad,pairs);
        auto& bodies=system.GetBodyInterface();
        BodyCreationSettings floor(new BoxShape(JPH::Vec3(10,0.5f,10)),RVec3(0,-0.5,0),Quat::sIdentity(),EMotionType::Static,0);
        BodyCreationSettings sphere(new SphereShape(0.5f),RVec3(0,4,0),Quat::sIdentity(),EMotionType::Dynamic,1);
        sphere.mRestitution=0.1f;
        ground=bodies.CreateAndAddBody(floor,EActivation::DontActivate);
        ball=bodies.CreateAndAddBody(sphere,EActivation::Activate);
        if(ground.IsInvalid()||ball.IsInvalid()) {
            for(auto id:{ground,ball}) if(!id.IsInvalid()){bodies.RemoveBody(id);bodies.DestroyBody(id);}
            throw std::runtime_error("Physics body creation failed");
        }
        system.OptimizeBroadPhase();
    }
    ~Impl(){auto& b=system.GetBodyInterface();for(auto id:{ball,ground}){b.RemoveBody(id);b.DestroyBody(id);}}
};
Physics::Physics():impl_(std::make_unique<Impl>()){}
Physics::~Physics()=default;
Vec3 Physics::position() const {
    auto p=impl_->system.GetBodyInterface().GetPosition(impl_->ball);
    return {p.GetX(),p.GetY(),p.GetZ()};
}
Vec3 Physics::step(){
    if(impl_->system.Update(1.f/60.f,1,&impl_->allocator,&impl_->jobs)!=JPH::EPhysicsUpdateError::None)
        throw std::runtime_error("Physics update failed");
    return position();
}
}
