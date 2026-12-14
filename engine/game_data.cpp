// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/game_data.hpp"
#include <sqlite3.h>
#include <bit>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>
namespace oce {
namespace {
using DB=std::unique_ptr<sqlite3,decltype(&sqlite3_close)>;
using Statement=std::unique_ptr<sqlite3_stmt,decltype(&sqlite3_finalize)>;
Statement query(sqlite3* db,const char* sql) {
    sqlite3_stmt* p=nullptr;
    auto rc=sqlite3_prepare_v2(db,sql,-1,&p,nullptr);
    Statement result(p,sqlite3_finalize);
    if(rc!=SQLITE_OK)throw std::runtime_error(sqlite3_errmsg(db));
    return result;
}
bool next(sqlite3_stmt* s){
    auto rc=sqlite3_step(s);
    if(rc==SQLITE_ROW)return true;
    if(rc==SQLITE_DONE)return false;
    throw std::runtime_error(sqlite3_errmsg(sqlite3_db_handle(s)));
}
void bind(sqlite3_stmt* s,int n,sqlite3_int64 value){
    if(sqlite3_bind_int64(s,n,value)!=SQLITE_OK)throw std::runtime_error("SQL bind failed");
}
std::string str(sqlite3_stmt* s,int i){
    if(sqlite3_column_type(s,i)==SQLITE_NULL)return {};
    const auto* p=sqlite3_column_text(s,i);
    int n=sqlite3_column_bytes(s,i);
    if(!p||n<0||n>16384)throw std::runtime_error("Invalid database text");
    return {reinterpret_cast<const char*>(p),static_cast<std::size_t>(n)};
}
std::uint32_t id(sqlite3_stmt* s,int i){
    if(sqlite3_column_type(s,i)!=SQLITE_INTEGER)throw std::runtime_error("Invalid form ID");
    auto n=sqlite3_column_int64(s,i);
    if(n<0||n>std::numeric_limits<std::uint32_t>::max())throw std::runtime_error("Form ID out of range");
    return static_cast<std::uint32_t>(n);
}
double number(sqlite3_stmt* s,int i){
    auto type=sqlite3_column_type(s,i);
    if(type!=SQLITE_INTEGER&&type!=SQLITE_FLOAT)throw std::runtime_error("Invalid numeric field");
    double n=sqlite3_column_double(s,i);
    if(!std::isfinite(n))throw std::runtime_error("Non-finite database coordinate");
    return n;
}
DB open(const std::filesystem::path& pack){
    auto path=Resources(pack).resolve("skyrim_world.db").u8string();
    sqlite3* ptr=nullptr;
    auto rc=sqlite3_open_v2(reinterpret_cast<const char*>(path.c_str()),&ptr,SQLITE_OPEN_READONLY,nullptr);
    DB db(ptr,sqlite3_close);
    if(rc!=SQLITE_OK)throw std::runtime_error(ptr?sqlite3_errmsg(ptr):"Database open failed");
    sqlite3_limit(db.get(),SQLITE_LIMIT_LENGTH,16*1024*1024);
    sqlite3_db_config(db.get(),SQLITE_DBCONFIG_TRUSTED_SCHEMA,0,nullptr);
    auto s=query(db.get(),"SELECT version FROM schema_info");
    if(!next(s.get())||id(s.get(),0)!=9||next(s.get()))
        throw std::runtime_error("Expected pinned Mudcrab world database schema 9");
    return db;
}
}
std::array<double,1089> decode_land(std::span<const unsigned char> b){
    // Skyrim VHGT: float offset, then 33x33 signed height deltas in units of eight.
    if(b.size()!=1096)throw std::runtime_error("Expected 1096-byte Skyrim VHGT");
    std::uint32_t raw=0;
    for(unsigned i=0;i<4;++i)raw|=std::uint32_t(b[i])<<(8*i);
    double origin=double(std::bit_cast<float>(raw))*8;
    std::array<double,1089> out{};
    auto delta=[](unsigned char v){return (v<128?int(v):int(v)-256)*8.0;};
    for(std::size_t y=0;y<33;++y){
        origin+=delta(b[4+y*33]);
        double height=origin;
        for(std::size_t x=0;x<33;++x){
            if(x)height+=delta(b[4+y*33+x]);
            if(!std::isfinite(height)||std::abs(height)>1e8)throw std::runtime_error("Invalid LAND height");
            out[y*33+x]=height;
        }
    }
    return out;
}
Vec3 creation_to_runtime(Vec3 p){return {p.x,p.z,-p.y};}
std::vector<Worldspace> list_worldspaces(const std::filesystem::path& pack){
    auto db=open(pack);
    auto s=query(db.get(),"SELECT id,editor_id FROM worldspaces ORDER BY id LIMIT 100001");
    std::vector<Worldspace> result;
    while(next(s.get())){
        if(result.size()==100000)throw std::runtime_error("Worldspace limit exceeded");
        result.push_back({id(s.get(),0),str(s.get(),1)});
    }
    return result;
}
std::vector<RecordCount> record_counts(const std::filesystem::path& pack){
    auto db=open(pack);
    auto s=query(db.get(),"SELECT record_type,count(*) FROM records GROUP BY record_type ORDER BY record_type LIMIT 4097");
    std::vector<RecordCount> result;
    while(next(s.get())){
        if(result.size()==4096)throw std::runtime_error("Record type limit exceeded");
        result.push_back({str(s.get(),0),static_cast<std::uint64_t>(sqlite3_column_int64(s.get(),1))});
    }
    return result;
}
namespace {
CellData read_cell(sqlite3* database,FormId world,int x,int y,bool with_refs){
    if(!world||x<-32768||x>32767||y<-32768||y>32767)throw std::invalid_argument("Invalid cell selection");
    // Keep cell selection and all following reads in one read transaction.
    if(sqlite3_exec(database,"BEGIN",nullptr,nullptr,nullptr)!=SQLITE_OK)throw std::runtime_error("Cannot begin database read");
    auto c=query(database,"SELECT c.id FROM cells c JOIN worldspaces w ON w.id=c.worldspace_id LEFT JOIN land l ON l.cell_id=c.id WHERE c.worldspace_id=?1 AND c.grid_x=?2 AND c.grid_y=?3 ORDER BY (l.cell_id IS NOT NULL) DESC,c.id DESC LIMIT 1");
    bind(c.get(),1,world);bind(c.get(),2,x);bind(c.get(),3,y);
    if(!next(c.get()))throw std::runtime_error("Exterior cell not found");
    CellData out{id(c.get(),0),world,x,y,std::nullopt,{}};
    c.reset();
    auto land=query(database,"SELECT heightmap FROM land WHERE cell_id=?1");
    bind(land.get(),1,out.id);
    if(next(land.get())){
        const auto* bytes=static_cast<const unsigned char*>(sqlite3_column_blob(land.get(),0));
        auto n=sqlite3_column_bytes(land.get(),0);
        if(!bytes||n!=1096)throw std::runtime_error("Invalid LAND blob");
        out.heights=decode_land({bytes,static_cast<std::size_t>(n)});
    }
    if(!with_refs)return out;
    std::size_t text_bytes=0;
    auto refs=query(database,R"sql(SELECT r.id,r.base_form_id,r.pos_x,r.pos_y,r.pos_z,r.rot_x,r.rot_y,r.rot_z,r.scale,s.model_path,r.header_flags FROM "references" r LEFT JOIN statics s ON s.id=r.base_form_id WHERE r.cell_id=?1 ORDER BY r.id LIMIT 100001)sql");
    bind(refs.get(),1,out.id);
    while(next(refs.get())){
        if(out.references.size()==100000)throw std::runtime_error("Cell reference limit exceeded");
        auto* p=refs.get();
        Reference ref{id(p,0),id(p,1),{number(p,2),number(p,3),number(p,4)},{number(p,5),number(p,6),number(p,7)},number(p,8),str(p,9),id(p,10)};
        if(ref.scale<=0)throw std::runtime_error("Invalid reference scale");
        text_bytes+=ref.model.size();
        if(text_bytes>32*1024*1024)throw std::runtime_error("Cell model path budget exceeded");
        out.references.push_back(std::move(ref));
    }
    return out;
}
}
CellData load_cell(const std::filesystem::path& pack,FormId world,int x,int y){
    auto db=open(pack);return read_cell(db.get(),world,x,y,true);
}
CellData load_cell_header(const std::filesystem::path& pack,FormId world,int x,int y){
    auto db=open(pack);return read_cell(db.get(),world,x,y,false);
}
std::vector<LandCell> list_land_cells(const std::filesystem::path& pack,FormId world){
    if(!world)throw std::invalid_argument("Invalid world ID");
    auto db=open(pack);
    auto s=query(db.get(),"SELECT DISTINCT c.grid_x,c.grid_y FROM cells c JOIN land l ON l.cell_id=c.id WHERE c.worldspace_id=?1 AND c.grid_x BETWEEN -32768 AND 32767 AND c.grid_y BETWEEN -32768 AND 32767 AND length(l.heightmap)=1096 ORDER BY abs(c.grid_x)+abs(c.grid_y),c.grid_x,c.grid_y LIMIT 32");
    bind(s.get(),1,world);
    std::vector<LandCell> out;
    while(next(s.get()))out.push_back({sqlite3_column_int(s.get(),0),sqlite3_column_int(s.get(),1)});
    return out;
}
World instantiate_cell(const CellData& cell){
    World world;
    // Diagnostic entities only. Preserve reference metadata in CellData; no gameplay enable-state evaluation yet.
    for(const auto& ref:cell.references)world.spawn(creation_to_runtime(ref.creation_position),ref.model);
    return world;
}
}
