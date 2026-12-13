// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/runtime.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <memory>
#include <algorithm>
#include <cmath>
namespace {
void require(bool ok){if(!ok)throw std::runtime_error(SDL_GetError());}
struct SDLSession {explicit SDLSession(SDL_InitFlags flags){require(SDL_Init(flags));}~SDLSession(){SDL_Quit();}};
int scene(){
    SDLSession s(SDL_INIT_VIDEO);
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("OpenCreationEngine 0.3.0 - synthetic runtime",800,600,0),SDL_DestroyWindow);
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
}
int main(int argc,char** argv){
    try{
        const std::string_view mode=argc>1?argv[1]:"--scene";
        if(mode=="--scene"&&argc<=2)return scene();
        if(mode=="--physics-smoke"&&argc==2){
            oce::Physics p;
            oce::Vec3 end;
            for(int i=0;i<300;++i)end=p.step();
            if(!std::isfinite(end.y)||end.y<0.35||end.y>0.65)throw std::runtime_error("Body did not settle on floor");
            std::cout<<"Settled y="<<end.y<<'\n';return 0;
        }
        if(mode=="--audio-smoke"&&argc==2){oce::audio_smoke(true);std::cout<<"OpenAL playback submitted\n";return 0;}
        if(mode=="--convert-skyrim"&&argc==5){
            SDLSession s(0);
            oce::convert_skyrim(std::filesystem::u8path(argv[2]),std::filesystem::u8path(argv[3]),std::filesystem::u8path(argv[4]));
            std::cout<<"Converted pack passed full upstream check\n";return 0;
        }
        std::cerr<<"Usage: oce_runtime [--scene | --physics-smoke | --audio-smoke | --convert-skyrim CONVERTER DATA NEW_SESSION]\n";return 2;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
