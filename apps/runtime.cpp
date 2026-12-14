// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/runtime.hpp"
#include "oce/runtime_state.h"
#include "oce/process.hpp"
#ifdef OCE_WITH_GAME_DATA
#include "oce/game_data.hpp"
#include "oce/render_session.hpp"
#include <charconv>
#include <cstring>
#endif
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <memory>
#include <algorithm>
#include <cmath>
namespace {
#ifdef OCE_WITH_GAME_DATA
template<class T> T integer(const char* raw){T v{};auto end=raw+std::strlen(raw);auto r=std::from_chars(raw,end,v);if(r.ec!=std::errc{}||r.ptr!=end)throw std::invalid_argument("Invalid decimal integer");return v;}
#endif
void require(bool ok){if(!ok)throw std::runtime_error(SDL_GetError());}
struct SDLSession {explicit SDLSession(SDL_InitFlags flags){require(SDL_Init(flags));}~SDLSession(){SDL_Quit();}};
#ifdef OCE_WITH_DIAGNOSTICS
int scene(){
    SDLSession s(SDL_INIT_VIDEO);
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("OpenCreationEngine 0.9.2 - synthetic runtime",800,600,0),SDL_DestroyWindow);
    require(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
    require(bool(renderer));
    oce::World world;
    oce::Physics physics;
    const auto entity=world.spawn(physics.position(),"synthetic:sphere");
    bool running=true;
    auto last=SDL_GetTicksNS();
    double accumulator=0;
    while(running){
        SDL_Event event;
        while(SDL_PollEvent(&event))if(event.type==SDL_EVENT_QUIT||(event.type==SDL_EVENT_KEY_DOWN&&event.key.key==SDLK_ESCAPE))running=false;
        if(!running)break;
        const auto now=SDL_GetTicksNS();
        accumulator+=std::min(0.1,double(now-last)/1e9);last=now;
        while(accumulator>=1.0/60){world.move(entity,physics.step());accumulator-=1.0/60;}
        auto* r=renderer.get();
        require(SDL_SetRenderDrawColor(r,24,28,38,255));require(SDL_RenderClear(r));
        SDL_FRect ground{50,500,700,25};
        require(SDL_SetRenderDrawColor(r,100,120,125,255));require(SDL_RenderFillRect(r,&ground));
        const auto y=world.get(entity).position.y;
        SDL_FRect body{360,float(500-y*80-40),80,80};
        require(SDL_SetRenderDrawColor(r,100,190,230,255));require(SDL_RenderFillRect(r,&body));
        require(SDL_RenderPresent(r));SDL_Delay(1);
    }
    return 0;
}
#endif
}
int main(int argc,char** argv){
    try{
        const std::string_view mode=argc>1?argv[1]:"--help";
        if(mode=="--probe-renderer"&&argc==3){
            SDLSession s(0);
            auto path=oce::process_path(std::filesystem::canonical(std::filesystem::u8path(argv[2])));
            std::unique_ptr<SDL_SharedObject,decltype(&SDL_UnloadObject)> lib(SDL_LoadObject(path.c_str()),SDL_UnloadObject);
            require(bool(lib));
            auto abi=reinterpret_cast<OceRuntimeAbi>(SDL_LoadFunction(lib.get(),"oce_runtime_abi"));
            auto run=reinterpret_cast<OceRuntimeRun>(SDL_LoadFunction(lib.get(),"oce_runtime_run"));
            if(!abi||!run||abi()!=OCE_RUNTIME_ABI||run(0,nullptr,nullptr,nullptr,nullptr)!=2)
                throw std::runtime_error("Renderer ABI probe failed");
            std::cout<<"Renderer ABI "<<abi()<<" exports OK\n";return 0;
        }
#ifdef OCE_WITH_DIAGNOSTICS
        if(mode=="--scene"&&argc<=2)return scene();
        if(mode=="--physics-smoke"&&argc==2){
            oce::Physics p;
            oce::Vec3 end;
            for(int i=0;i<300;++i)end=p.step();
            if(!std::isfinite(end.y)||end.y<0.35||end.y>0.65)throw std::runtime_error("Body did not settle on floor");
            std::cout<<"Settled y="<<end.y<<'\n';return 0;
        }
        if(mode=="--audio-smoke"&&argc==2){oce::audio_smoke(true);std::cout<<"OpenAL playback submitted\n";return 0;}
#endif
#ifdef OCE_WITH_GAME_DATA
        if((mode=="--play-skyrim"&&argc==9)||(mode=="--capture-skyrim"&&argc==10)){
            SDLSession s(0);
            oce::render_skyrim(std::filesystem::u8path(argv[2]),std::filesystem::u8path(argv[3]),std::filesystem::u8path(argv[4]),
                integer<oce::FormId>(argv[5]),integer<int>(argv[6]),integer<int>(argv[7]),argv[8],
                argc==10?std::filesystem::u8path(argv[9]):std::filesystem::path{});
            return 0;
        }
        if(mode=="--land-cells"&&argc==4){
            for(const auto& c:oce::list_land_cells(std::filesystem::u8path(argv[2]),integer<oce::FormId>(argv[3])))std::cout<<c.x<<" "<<c.y<<'\n';
            return 0;
        }
        if(mode=="--worldspaces"&&argc==3){
            for(const auto& w:oce::list_worldspaces(std::filesystem::u8path(argv[2])))std::cout<<w.id<<" "<<w.editor_id<<'\n';
            return 0;
        }
        if(mode=="--records"&&argc==3){
            for(const auto& row:oce::record_counts(std::filesystem::u8path(argv[2])))std::cout<<row.type<<" "<<row.count<<'\n';
            return 0;
        }
        if(mode=="--cell-header"&&argc==6){
            const auto cell=oce::load_cell_header(std::filesystem::u8path(argv[2]),integer<oce::FormId>(argv[3]),integer<int>(argv[4]),integer<int>(argv[5]));
            if(!cell.heights)throw std::runtime_error("Selected exterior cell has no LAND data");
            std::cout<<"cell="<<cell.id<<" heights="<<cell.heights->size()<<'\n';
            return 0;
        }
        if((mode=="--cell"||mode=="--view-cell")&&argc==6){
            auto cell=oce::load_cell(std::filesystem::u8path(argv[2]),integer<oce::FormId>(argv[3]),integer<int>(argv[4]),integer<int>(argv[5]));
            auto world=oce::instantiate_cell(cell);
            std::cout<<"cell="<<cell.id<<" entities="<<world.entities().size()<<" heights="<<(cell.heights?cell.heights->size():0)<<'\n';
            if(mode=="--view-cell")oce::preview_cell(cell);
            return 0;
        }
#endif
        if(mode=="--convert-skyrim"&&(argc==5||argc==6)){
            SDLSession s(0);
            oce::convert_skyrim(std::filesystem::u8path(argv[2]),std::filesystem::u8path(argv[3]),std::filesystem::u8path(argv[4]),argc==6?std::filesystem::u8path(argv[5]):std::filesystem::path{});
            std::cout<<"Converted pack passed full upstream check\n";return 0;
        }
        std::cerr<<"Usage: oce_runtime [--probe-renderer LIBRARY | --scene | --physics-smoke | --audio-smoke | --convert-skyrim CONVERTER DATA NEW_SESSION [PLUGINS] | --worldspaces PACK | --land-cells PACK WORLD | --records PACK | --cell-header PACK WORLD X Y | --cell PACK WORLD X Y | --view-cell PACK WORLD X Y | --play-skyrim RENDERER_LIBRARY CONVERTER PACK WORLD X Y PROFILE | --capture-skyrim RENDERER CONVERTER PACK WORLD X Y PROFILE NEW_REPORT_DIR]\n";return 2;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
