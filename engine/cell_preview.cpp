// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/game_data.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <memory>
#include <stdexcept>
namespace oce {
void preview_cell(const CellData& cell){
    if(!SDL_Init(SDL_INIT_VIDEO))throw std::runtime_error(SDL_GetError());
    struct Quit{~Quit(){SDL_Quit();}} quit;
    auto check=[](bool ok){if(!ok)throw std::runtime_error(SDL_GetError());};
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("OCE 0.4.0 - exterior cell diagnostic",792,792,0),SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
    check(bool(renderer));
    auto world=instantiate_cell(cell);
    double lo=0,hi=0;
    if(cell.heights){auto range=std::minmax_element(cell.heights->begin(),cell.heights->end());lo=*range.first;hi=*range.second;}
    auto* r=renderer.get();
    bool running=true;
    while(running){
        SDL_Event e;
        while(SDL_PollEvent(&e))if(e.type==SDL_EVENT_QUIT||(e.type==SDL_EVENT_KEY_DOWN&&e.key.key==SDLK_ESCAPE))running=false;
        if(!running)break;
        check(SDL_SetRenderDrawColor(r,25,30,40,255));check(SDL_RenderClear(r));
        if(cell.heights){
            for(int y=0;y<32;++y)for(int x=0;x<32;++x){
                auto h=(*cell.heights)[y*33+x];
                auto shade=static_cast<Uint8>(45+180*std::clamp((h-lo)/std::max(hi-lo,1.0),0.0,1.0));
                SDL_FRect tile{12.f+24.f*x,12.f+24.f*(31-y),24.f,24.f};
                check(SDL_SetRenderDrawColor(r,shade/2,shade,shade/2,255));
                check(SDL_RenderFillRect(r,&tile));
            }
        }
        check(SDL_SetRenderDrawColor(r,240,190,90,255));
        for(const auto& [key,entity]:world.entities()){
            const double x=entity.position.x-double(cell.grid_x)*4096;
            const double y=-entity.position.z-double(cell.grid_y)*4096;
            if(x<0||x>=4096||y<0||y>=4096)continue;
            SDL_FRect dot{float(12+x/4096*768)-2,float(780-y/4096*768)-2,4,4};
            check(SDL_RenderFillRect(r,&dot));
        }
        check(SDL_RenderPresent(r));SDL_Delay(16);
    }
}
}
