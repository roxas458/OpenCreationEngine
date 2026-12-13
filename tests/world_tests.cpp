// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/world.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
void require(bool ok){if(!ok)throw std::runtime_error("World contract failed");}
template<class F> void rejects(F f){try{f();}catch(const std::exception&){return;}throw std::runtime_error("Expected rejection");}
int main(){
    namespace fs=std::filesystem;
    try{
        oce::World w;auto a=w.spawn({1,2,3},"mesh.nif");
        w.move(a,{4,5,6});require(w.get(a).position.y==5);
        rejects([&]{w.move(a,{0,std::numeric_limits<double>::infinity(),0});});
        require(w.remove(a));require(!w.remove(a));require(w.spawn({})!=a);
        rejects([&]{w.get(a);});
        auto path=fs::temp_directory_path()/("oce-world-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        require(fs::create_directory(path));
        struct Cleanup{fs::path p;~Cleanup(){std::error_code e;fs::remove_all(p,e);}} cleanup{path};
        std::ofstream(path/"mesh.nif")<<"fixture";
        oce::Resources r(path);
        require(r.resolve("mesh.nif")==fs::canonical(path/"mesh.nif"));
        rejects([&]{r.resolve("../mesh.nif");});
        rejects([&]{r.resolve(path/"mesh.nif");});
        rejects([&]{r.resolve("missing");});
        std::cout<<"World contracts passed\n";return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
