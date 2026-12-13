// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/process.hpp"
#include <SDL3/SDL.h>
#include <memory>
#include <stdexcept>
namespace oce {
std::string process_path(const std::filesystem::path& p){auto u=p.u8string();return {u.begin(),u.end()};}
void run_process(const std::vector<std::string>& args){
    if(args.empty()||args.front().empty())throw std::invalid_argument("Missing executable");
    std::vector<const char*> raw;
    raw.reserve(args.size()+1);
    for(const auto& arg:args){
        if(arg.find('\0')!=std::string::npos)throw std::invalid_argument("NUL in process argument");
        raw.push_back(arg.c_str());
    }
    raw.push_back(nullptr);
    std::unique_ptr<SDL_Process,decltype(&SDL_DestroyProcess)> process(SDL_CreateProcess(raw.data(),false),SDL_DestroyProcess);
    if(!process)throw std::runtime_error(std::string("Process start failed: ")+SDL_GetError());
    int code=-1;
    if(!SDL_WaitProcess(process.get(),true,&code))throw std::runtime_error(std::string("Process wait failed: ")+SDL_GetError());
    if(code!=0)throw std::runtime_error("Process failed: "+args.front()+", exit="+std::to_string(code));
}
}
