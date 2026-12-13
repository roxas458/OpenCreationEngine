// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/core.hpp"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <chrono>
#include <string_view>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
void require(bool v) { if(!v) throw std::runtime_error("Test assertion failed"); }
template<class F> void rejects(F f) {
    try {f();} catch(const std::exception&) {return;}
    throw std::runtime_error("Expected rejection");
}
void mark(const char* label){std::cout<<label<<std::endl;}
int main(int argc,char** argv) {
    using namespace oce;
#ifdef _WIN32
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX|SEM_NOOPENFILEERRORBOX);
#endif
    try {
        if(argc<2)throw std::invalid_argument("Expected test selector");
        const std::string_view mode=argv[1];
        std::array<unsigned char,24> b{'T','E','S','4'};
        if(mode=="format"&&argc==2){
            mark("format: TES3/TES4 validation");
            check_format(Game::skyrim_se,b);
            rejects([&]{check_format(Game::morrowind,b);});
            rejects([&]{check_format(Game::skyrim_se,{b.data(),12});});
            rejects([]{parse_game("unknown");});
            require(header_size(Game::oblivion)==20);
            require(header_size(Game::morrowind)==16);
            require(header_size(Game::new_vegas)==24);
        }
#ifdef OCE_WITH_RECAST
        else if(mode=="navigation"&&argc==2){
            mark("Recast: rasterization and compact field");
            require(navigation_smoke()>0);
        }
#endif
#ifdef OCE_WITH_NIFLY
        else if(mode=="nif"&&argc==2){
            mark("Nifly: missing model");
            require(!inspect_nif("nonexistent-oce-test-file.nif"));
        }
#endif
        else if(mode=="bridge"&&argc==3){
            auto p=std::filesystem::temp_directory_path()/("oce-header-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".esm");
            struct Cleanup {std::filesystem::path p; ~Cleanup(){std::error_code e;std::filesystem::remove(p,e);}} cleanup{p};
            auto write=[&](auto& bytes){std::ofstream f(p,std::ios::binary|std::ios::trunc);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());require(bool(f));};
            mark("bridge: valid TES4");
            write(b);
            auto h=inspect_plugin(Game::skyrim_se,p,argv[2]);require(h.header_bytes==24&&h.payload_bytes==0);
            mark("bridge: truncated payload");
            b[4]=1;write(b);rejects([&]{inspect_plugin(Game::skyrim_se,p,argv[2]);});
            mark("bridge: invalid DLL image");
            b[4]=0;write(b);rejects([&]{inspect_plugin(Game::skyrim_se,p,p);});
            mark("bridge: valid TES3");
            b[3]='3';write(b);require(inspect_plugin(Game::morrowind,p,argv[2]).header_bytes==16);
        }else throw std::invalid_argument("Unknown test selector or arguments");
        mark("contract passed");return 0;
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
