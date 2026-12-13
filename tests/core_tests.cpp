// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/core.hpp"
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <chrono>
void require(bool v) { if(!v) throw std::runtime_error("Test assertion failed"); }
template<class F> void rejects(F f) {
    try {f();} catch(const std::exception&) {return;}
    throw std::runtime_error("Expected rejection");
}
int main(int argc,char** argv) {
    using namespace oce;
    try {
        std::array<unsigned char,24> b{'T','E','S','4'};
        check_format(Game::skyrim_se,b);
        rejects([&]{check_format(Game::morrowind,b);});
        rejects([&]{check_format(Game::skyrim_se,{b.data(),12});});
        rejects([]{parse_game("unknown");});
        require(header_size(Game::oblivion)==20);
        require(header_size(Game::morrowind)==16);
        require(header_size(Game::new_vegas)==24);
#ifdef OCE_WITH_RECAST
        require(navigation_smoke()>0);
#endif
#ifdef OCE_WITH_NIFLY
        require(!inspect_nif("nonexistent-oce-test-file.nif"));
#endif
        if(argc==2) {
            auto p=std::filesystem::temp_directory_path()/("oce-header-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())+".esm");
            struct Cleanup {std::filesystem::path p; ~Cleanup(){std::error_code e;std::filesystem::remove(p,e);}} cleanup{p};
            auto write=[&](auto& bytes){std::ofstream f(p,std::ios::binary|std::ios::trunc);f.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());require(bool(f));};
            write(b);
            auto h=inspect_plugin(Game::skyrim_se,p,argv[1]);require(h.header_bytes==24&&h.payload_bytes==0);
            b[4]=1;write(b);rejects([&]{inspect_plugin(Game::skyrim_se,p,argv[1]);});
            b[4]=0;write(b);rejects([&]{inspect_plugin(Game::skyrim_se,p,p);});
            b[3]='3';write(b);require(inspect_plugin(Game::morrowind,p,argv[1]).header_bytes==16);
        }
        std::cout<<"core contracts passed\n"; return 0;
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
