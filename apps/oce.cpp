// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/core.hpp"
#include "oce/mesh.hpp"
#include <iostream>
#include <string_view>
#include <exception>
int main(int argc,char** argv) {
    try {
        if(argc==5 && std::string_view(argv[1])=="inspect-plugin") {
            auto h=oce::inspect_plugin(oce::parse_game(argv[2]),argv[3],argv[4]);
            std::cout<<"header_bytes="<<h.header_bytes<<" payload_bytes="<<h.payload_bytes<<'\n';
            return 0;
        }
#ifdef OCE_WITH_RECAST
        if(argc==2 && std::string_view(argv[1])=="nav-smoke") {
            auto n=oce::navigation_smoke();
            std::cout<<"walkable_spans="<<n<<'\n'; return n>0?0:1;
        }
#endif
#ifdef OCE_WITH_NIFLY
        if(argc==3 && std::string_view(argv[1])=="mesh-nif") {
            auto meshes=oce::read_nif_geometry(std::filesystem::u8path(argv[2]));
            std::size_t vertices=0,triangles=0;
            for(const auto& mesh:meshes){vertices+=mesh.vertices.size();triangles+=mesh.triangles.size();}
            std::cout<<"shapes="<<meshes.size()<<" vertices="<<vertices<<" triangles="<<triangles<<'\n';return 0;
        }
        if(argc==3 && std::string_view(argv[1])=="inspect-nif") {
            bool valid=oce::inspect_nif(argv[2]); std::cout<<(valid?"valid":"invalid")<<'\n';
            return valid?0:1;
        }
#endif
        std::cerr<<"Usage: oce inspect-plugin GAME FILE BRIDGE | nav-smoke | inspect-nif FILE | mesh-nif FILE\n";
        return 2;
    } catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
}
