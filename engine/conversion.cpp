// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/runtime.hpp"
#include <SDL3/SDL.h>
#include <vector>
#include <stdexcept>
#include <string>
namespace oce {
namespace fs=std::filesystem;
namespace {
std::string utf8(const fs::path& p){auto u=p.u8string();return {u.begin(),u.end()};}
void run(const std::vector<std::string>& args){
    std::vector<const char*> raw;
    for(const auto& arg:args)raw.push_back(arg.c_str());
    raw.push_back(nullptr);
    SDL_Process* process=SDL_CreateProcess(raw.data(),false);
    if(!process)throw std::runtime_error(std::string("Converter start: ")+SDL_GetError());
    int code=-1;
    bool ok=SDL_WaitProcess(process,true,&code);
    SDL_DestroyProcess(process);
    if(!ok||code!=0)throw std::runtime_error("Converter failed, exit="+std::to_string(code));
}
}
void convert_skyrim(const fs::path& executable,const fs::path& data,const fs::path& session,const fs::path& plugins){
    const auto converter=fs::canonical(executable),input=fs::canonical(data);
    if(!fs::is_regular_file(converter)||!fs::is_directory(input)||!fs::is_regular_file(input/"Skyrim.esm"))
        throw std::invalid_argument("Expected converter executable and Skyrim Data directory");
    const auto output=fs::weakly_canonical(fs::absolute(session));
    auto i=input.begin(),o=output.begin();
    while(i!=input.end()&&o!=output.end()&&*i==*o){++i;++o;}
    if(i==input.end()||o==output.end())throw std::invalid_argument("Session must be separate from game Data");
    if(!fs::create_directory(output))throw std::invalid_argument("Use a new session directory with an existing parent");
    const auto pack=output/"pack";
    std::vector<std::string> args{utf8(converter),utf8(input),utf8(pack),"--record-reader","inhouse","--fail-fast","--report-json",utf8(output/"conversion.json")};
    if(!plugins.empty()){
        auto selected=fs::canonical(plugins);
        if(!fs::is_regular_file(selected))throw std::invalid_argument("Invalid plugin list");
        args.push_back("--plugins-file");args.push_back(utf8(selected));
    }
    run(args);
    run({utf8(converter),"check",utf8(pack),"--full"});
    Resources checked(pack);
    // Require the upstream conversion report as well as a successful integrity check.
    if(!fs::is_regular_file(output/"conversion.json"))throw std::runtime_error("Conversion report missing");
}
}
