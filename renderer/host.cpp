// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/render_session.hpp"
#include "oce/process.hpp"
#include "oce/session_state.hpp"
#ifdef OCE_WITH_RECAST
#include "oce/navigation.hpp"
#endif
#include <SDL3/SDL.h>
#include <memory>
#include <iostream>
#include <stdexcept>
namespace oce {
namespace fs=std::filesystem;
void render_skyrim(const fs::path& renderer,const fs::path& converter,const fs::path& pack,
    FormId world,int x,int y,std::string_view profile,const fs::path& report){
    if(profile!="low"&&profile!="balanced"&&profile!="high")throw std::invalid_argument("Unknown render profile");
    if(world==0||x<-32768||x>32767||y<-32768||y>32767)throw std::invalid_argument("Invalid exterior grid");
    auto backend=fs::canonical(renderer),check=fs::canonical(converter),assets=fs::canonical(pack);
    if(!fs::is_regular_file(backend)||!fs::is_regular_file(check)||!fs::is_directory(assets))
        throw std::invalid_argument("Expected renderer, converter and pack directory");
    // Use the same validated pack and coordinates as the native C++ data module.
    auto cell=load_cell(assets,world,x,y);
    if(!report.empty()){
        auto out=fs::weakly_canonical(fs::absolute(report));
        if(fs::exists(out)||!fs::is_directory(out.parent_path()))throw std::invalid_argument("Use a new report directory");
        auto a=assets.begin(),b=out.begin();
        while(a!=assets.end()&&b!=out.end()&&*a==*b){++a;++b;}
        if(a==assets.end()||b==out.end())throw std::invalid_argument("Report directory must be separate from pack");
    }
    std::cout<<"Starting cell "<<cell.id<<", references="<<cell.references.size()<<", profile="<<profile<<std::endl;
    run_process({process_path(check),"check",process_path(assets),"--full"});
    std::vector<std::string> args{process_path(backend),process_path(assets),std::to_string(world),std::to_string(x),std::to_string(y),std::string(profile)};
    if(!report.empty()){
        args.push_back("--capture");
        args.push_back(process_path(fs::absolute(report)));
    }
    if(report.empty()){
        // In-process interactive runtime. Keep the module loaded until process exit:
        // the GPU/window backend may retain process-lifetime callbacks.
        auto* library=SDL_LoadObject(process_path(backend).c_str());
        if(!library)throw std::runtime_error(std::string("Cannot load renderer library: ")+SDL_GetError());
        auto abi=reinterpret_cast<OceRuntimeAbi>(SDL_LoadFunction(library,"oce_runtime_abi"));
        auto run=reinterpret_cast<OceRuntimeRun>(SDL_LoadFunction(library,"oce_runtime_run"));
        if(!abi||!run||abi()!=OCE_RUNTIME_ABI){
            SDL_UnloadObject(library);
            throw std::runtime_error("Renderer ABI mismatch");
        }
        struct HostState {
            SessionState state;
#ifdef OCE_WITH_RECAST
            NavCache nav;
            explicit HostState(const fs::path& pack):nav(pack){}
#else
            explicit HostState(const fs::path&){}
#endif
        } context(assets);
        auto receive=+[](void* user,const OceSnapshot* snapshot) noexcept {
            static_cast<HostState*>(user)->state.receive(snapshot);
        };
        OceNavPath navigate=nullptr;
#ifdef OCE_WITH_RECAST
        navigate=+[](void* user,uint32_t world,int32_t x,int32_t y,const float* a,const float* b,float* out,uint32_t cap) noexcept ->uint32_t {
            try{return static_cast<HostState*>(user)->nav.path(world,x,y,a,b,out,cap);}
            catch(...){return 0;}
        };
#endif
        auto& state=context.state;
        std::vector<const char*> raw;
        for(std::size_t i=1;i<args.size();++i)raw.push_back(args[i].c_str());
        const auto result=run(static_cast<uint32_t>(raw.size()),raw.data(),receive,navigate,&context);
        if(result!=0||state.invalid()||!state.latest())
            throw std::runtime_error("Native runtime did not produce valid state, code="+std::to_string(result));
        const auto& f=*state.latest();
        std::cout<<"Runtime final frame="<<f.sequence<<" world="<<f.world<<" interior="<<f.interior<<" player=("<<f.player[0]<<","<<f.player[1]<<","<<f.player[2]<<")"<<std::endl;
        return;
    }
    run_process(args);
    if(!report.empty()){
        for(const auto* name:{"benchmark.json","world.png"}){
            auto file=report/name;
            if(!fs::is_regular_file(file)||fs::file_size(file)==0)throw std::runtime_error("Capture evidence missing: "+std::string(name));
        }
    }
}
}
