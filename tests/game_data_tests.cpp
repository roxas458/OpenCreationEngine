// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/game_data.hpp"
#include <sqlite3.h>
#include <chrono>
#include <iostream>
#include <memory>
#include <stdexcept>
void require(bool ok){if(!ok)throw std::runtime_error("Game data contract failed");}
template<class F> void rejects(F f){try{f();}catch(const std::exception&){return;}throw std::runtime_error("Expected rejection");}
int main(){
    namespace fs=std::filesystem;
    try{
        std::array<unsigned char,1096> raw{};
        raw[4]=1;raw[5]=255;raw[37]=2;
        auto h=oce::decode_land(raw);
        require(h[0]==8&&h[1]==0&&h[33]==24);
        rejects([&]{oce::decode_land({raw.data(),100});});
        auto root=fs::temp_directory_path()/("oce-data-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        require(fs::create_directory(root));
        struct Cleanup{fs::path p;~Cleanup(){std::error_code e;fs::remove_all(p,e);}} cleanup{root};
        sqlite3* p=nullptr;auto name=(root/"skyrim_world.db").u8string();
        int status=sqlite3_open(reinterpret_cast<const char*>(name.c_str()),&p);
        std::unique_ptr<sqlite3,decltype(&sqlite3_close)> db(p,sqlite3_close);
        require(status==SQLITE_OK);
        const char* sql=R"sql(
            CREATE TABLE schema_info(version INTEGER);INSERT INTO schema_info VALUES(9);
            CREATE TABLE worldspaces(id INTEGER PRIMARY KEY,editor_id TEXT);INSERT INTO worldspaces VALUES(60,'Fixture');
            CREATE TABLE cells(id INTEGER PRIMARY KEY,worldspace_id INTEGER,grid_x INTEGER,grid_y INTEGER);
            INSERT INTO cells VALUES(10,60,2,-3),(11,60,2,-3),(12,60,0,0);
            CREATE TABLE land(cell_id INTEGER PRIMARY KEY,heightmap BLOB);INSERT INTO land VALUES(10,zeroblob(1096));
            CREATE TABLE statics(id INTEGER PRIMARY KEY,model_path TEXT);INSERT INTO statics VALUES(3,'meshes/test.nif');
            CREATE TABLE "references"(id INTEGER PRIMARY KEY,cell_id INTEGER,base_form_id INTEGER,pos_x REAL,pos_y REAL,pos_z REAL,rot_x REAL,rot_y REAL,rot_z REAL,scale REAL,header_flags INTEGER);
            INSERT INTO "references" VALUES(20,10,3,8300,-12000,100,0,0,0,1,0),(21,10,4,8301,-12000,101,0,0,0,1,0);
            CREATE TABLE records(record_type TEXT);INSERT INTO records VALUES('CELL'),('REFR'),('REFR');
        )sql";
        require(sqlite3_exec(db.get(),sql,nullptr,nullptr,nullptr)==SQLITE_OK);
        db.reset();
        require(oce::list_worldspaces(root).size()==1);
        require(oce::record_counts(root).size()==2);
        auto grids=oce::list_land_cells(root,60);
        require(grids.size()==1&&grids[0].x==2&&grids[0].y==-3);
        require(oce::list_land_cells(root,999).empty());
        auto header=oce::load_cell_header(root,60,2,-3);
        require(header.id==10&&header.heights&&header.references.empty());
        auto cell=oce::load_cell(root,60,2,-3);
        require(cell.id==10&&cell.heights&&cell.references.size()==2);
        require(cell.references[0].model=="meshes/test.nif"&&cell.references[1].model.empty());
        auto world=oce::instantiate_cell(cell);
        require(world.entities().size()==2&&world.get(1).position.y==100&&world.get(1).position.z==12000);
        require(!oce::load_cell(root,60,0,0).heights);
        require(!oce::load_cell_header(root,60,0,0).heights);
        rejects([&]{oce::load_cell_header(root,60,99,99);});
        // Boot preflight must not materialize diagnostic references.
        p=nullptr;
        status=sqlite3_open(reinterpret_cast<const char*>(name.c_str()),&p);
        db.reset(p);
        require(status==SQLITE_OK);
        require(sqlite3_exec(db.get(),"UPDATE \"references\" SET scale=0 WHERE id=20",nullptr,nullptr,nullptr)==SQLITE_OK);
        db.reset();
        auto preflight=oce::load_cell_header(root,60,2,-3);
        require(preflight.heights&&preflight.references.empty());
        rejects([&]{oce::load_cell(root,60,2,-3);});
        rejects([&]{oce::load_cell(root,60,99,99);});
        std::cout<<"Game data contracts passed\n";return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
