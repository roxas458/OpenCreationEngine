// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/navigation.hpp"
#include <Recast.h>
#include <DetourNavMesh.h>
#include <DetourNavMeshBuilder.h>
#include <DetourNavMeshQuery.h>
#include <DetourAlloc.h>
#include <DetourStatus.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>
#include <stdexcept>
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <deque>
namespace oce {
namespace {
template<class T,void(*Free)(T*)> using Ptr=std::unique_ptr<T,decltype(Free)>;
void require(bool ok){if(!ok)throw std::runtime_error("Terrain navigation build failed");}
bool point(const float* p){
    return p&&std::isfinite(p[0])&&std::isfinite(p[1])&&std::isfinite(p[2])&&
        p[0]>=0&&p[0]<=4096&&p[2]>=-4096&&p[2]<=0&&std::abs(p[1])<1e7f;
}
}
struct TerrainNav::Impl{
    Ptr<dtNavMesh,dtFreeNavMesh> mesh{dtAllocNavMesh(),dtFreeNavMesh};
    Ptr<dtNavMeshQuery,dtFreeNavMeshQuery> query{dtAllocNavMeshQuery(),dtFreeNavMeshQuery};
};
TerrainNav::TerrainNav(const std::array<double,1089>& h):impl_(std::make_unique<Impl>()){
    require(bool(impl_->mesh)&&bool(impl_->query));
    std::vector<float> verts;std::vector<int> tris;
    verts.reserve(1089*3);tris.reserve(32*32*6);
    for(int y=0;y<33;++y)for(int x=0;x<33;++x){
        auto v=h[y*33+x];require(std::isfinite(v)&&std::abs(v)<1e7);
        verts.insert(verts.end(),{float(x*128),float(v),float(-y*128)});
    }
    for(int y=0;y<32;++y)for(int x=0;x<32;++x){
        int a=y*33+x,b=a+1,c=a+33,d=c+1;
        tris.insert(tris.end(),{a,b,c,b,d,c}); // upward facing after Z-up -> Y-up
    }
    auto [lo,hi]=std::minmax_element(h.begin(),h.end());
    require(*hi-*lo<60000); // bound compact-field height encoding
    constexpr float cs=32,ch=8;
    constexpr int height=16,climb=4,radius=1;
    const float mn[3]={0,float(*lo-64),-4096},mx[3]={4096,float(*hi+256),0};
    rcContext ctx(false);
    Ptr<rcHeightfield,rcFreeHeightField> field(rcAllocHeightfield(),rcFreeHeightField);
    Ptr<rcCompactHeightfield,rcFreeCompactHeightfield> compact(rcAllocCompactHeightfield(),rcFreeCompactHeightfield);
    Ptr<rcContourSet,rcFreeContourSet> contours(rcAllocContourSet(),rcFreeContourSet);
    Ptr<rcPolyMesh,rcFreePolyMesh> poly(rcAllocPolyMesh(),rcFreePolyMesh);
    Ptr<rcPolyMeshDetail,rcFreePolyMeshDetail> detail(rcAllocPolyMeshDetail(),rcFreePolyMeshDetail);
    require(field&&compact&&contours&&poly&&detail);
    require(rcCreateHeightfield(&ctx,*field,128,128,mn,mx,cs,ch));
    const auto count=static_cast<int>(tris.size()/3);
    std::vector<unsigned char> areas(count,0);
    rcMarkWalkableTriangles(&ctx,40,verts.data(),1089,tris.data(),count,areas.data());
    require(rcRasterizeTriangles(&ctx,verts.data(),1089,tris.data(),areas.data(),count,*field,climb));
    rcFilterLedgeSpans(&ctx,height,climb,*field);
    rcFilterWalkableLowHeightSpans(&ctx,height,*field);
    require(rcBuildCompactHeightfield(&ctx,height,climb,*field,*compact));
    require(rcErodeWalkableArea(&ctx,radius,*compact));
    require(rcBuildDistanceField(&ctx,*compact));
    require(rcBuildRegions(&ctx,*compact,0,8,20));
    require(rcBuildContours(&ctx,*compact,1.3f,12,*contours));
    require(rcBuildPolyMesh(&ctx,*contours,6,*poly)&&poly->npolys>0);
    require(rcBuildPolyMeshDetail(&ctx,*poly,*compact,cs*6,ch,*detail));
    for(int i=0;i<poly->npolys;++i)poly->flags[i]=1;
    dtNavMeshCreateParams p{};
    p.verts=poly->verts;p.vertCount=poly->nverts;p.polys=poly->polys;
    p.polyFlags=poly->flags;p.polyAreas=poly->areas;p.polyCount=poly->npolys;p.nvp=poly->nvp;
    p.detailMeshes=detail->meshes;p.detailVerts=detail->verts;p.detailVertsCount=detail->nverts;
    p.detailTris=detail->tris;p.detailTriCount=detail->ntris;
    std::copy_n(poly->bmin,3,p.bmin);std::copy_n(poly->bmax,3,p.bmax);
    p.walkableHeight=height*ch;p.walkableRadius=radius*cs;p.walkableClimb=climb*ch;p.cs=cs;p.ch=ch;p.buildBvTree=true;
    unsigned char* data=nullptr;int size=0;
    require(dtCreateNavMeshData(&p,&data,&size));
    auto status=impl_->mesh->init(data,size,DT_TILE_FREE_DATA);
    if(dtStatusFailed(status)){dtFree(data);throw std::runtime_error("Detour tile init failed");}
    require(dtStatusSucceed(impl_->query->init(impl_->mesh.get(),2048)));
}
TerrainNav::~TerrainNav()=default;
unsigned TerrainNav::path(const float* start,const float* goal,float* out,unsigned cap)const{
    if(!point(start)||!point(goal)||!out||cap<2||cap>64)return 0;
    dtQueryFilter filter;filter.setIncludeFlags(1);
    const float extent[3]={48,128,48};
    float a[3]{},b[3]{};dtPolyRef first=0,last=0;
    auto& q=*impl_->query;
    if(dtStatusFailed(q.findNearestPoly(start,extent,&filter,&first,a))||!first||
       dtStatusFailed(q.findNearestPoly(goal,extent,&filter,&last,b))||!last)return 0;
    dtPolyRef corridor[256]{};int n=0;
    auto status=q.findPath(first,last,a,b,&filter,corridor,&n,256);
    if(dtStatusFailed(status)||dtStatusDetail(status,DT_PARTIAL_RESULT)||dtStatusDetail(status,DT_BUFFER_TOO_SMALL)||n<1||corridor[n-1]!=last)return 0;
    unsigned char flags[64]{};int used=0;
    status=q.findStraightPath(a,b,corridor,n,out,flags,nullptr,&used,static_cast<int>(cap));
    if(dtStatusFailed(status)||dtStatusDetail(status,DT_BUFFER_TOO_SMALL)||used<2||!(flags[used-1]&DT_STRAIGHTPATH_END))return 0;
    return static_cast<unsigned>(used);
}
struct NavCache::Impl{
    std::filesystem::path pack;
    using Key=std::tuple<FormId,int,int>;
    struct Entry{std::shared_ptr<TerrainNav> mesh;std::uint64_t stamp;bool pending;};
    std::map<Key,Entry> cells;
    std::deque<Key> jobs;
    std::mutex mutex;
    std::condition_variable cv;
    bool stopping=false;
    std::uint64_t stamp=0;
    std::thread worker;
    explicit Impl(std::filesystem::path p):pack(std::move(p)),worker([this]{work();}){}
    ~Impl(){
        {std::lock_guard lock(mutex);stopping=true;jobs.clear();}
        cv.notify_one();
        worker.join();
    }
    void work(){
        for(;;){
            Key key;
            {
                std::unique_lock lock(mutex);
                cv.wait(lock,[this]{return stopping||!jobs.empty();});
                if(stopping)return;
                key=jobs.front();jobs.pop_front();
            }
            std::shared_ptr<TerrainNav> mesh;
            try{
                const auto [world,x,y]=key;
                auto c=load_cell_header(pack,world,x,y);
                if(c.heights)mesh=std::make_shared<TerrainNav>(*c.heights);
            }catch(const std::exception&){}
            {
                std::lock_guard lock(mutex);
                auto& e=cells.at(key);
                e.mesh=std::move(mesh);e.pending=false;
            }
        }
    }
};
NavCache::NavCache(std::filesystem::path pack):impl_(std::make_unique<Impl>(std::move(pack))){}
NavCache::~NavCache()=default;
unsigned NavCache::path(FormId world,int x,int y,const float* a,const float* b,float* out,unsigned cap){
    if(!world||x<-32768||x>32767||y<-32768||y>32767||!point(a)||!point(b)||!out||cap<2||cap>64)return 0;
    const Impl::Key key{world,x,y};
    std::shared_ptr<TerrainNav> mesh;
    {
        std::lock_guard lock(impl_->mutex);
        auto& cells=impl_->cells;
        auto i=cells.find(key);
        if(i==cells.end()){
            if(cells.size()>=8){
                auto oldest=cells.end();
                for(auto it=cells.begin();it!=cells.end();++it)
                    if(!it->second.pending&&(oldest==cells.end()||it->second.stamp<oldest->second.stamp))oldest=it;
                if(oldest==cells.end())return 0;
                cells.erase(oldest);
            }
            auto entry=cells.emplace(key,Impl::Entry{nullptr,++impl_->stamp,true}).first;
            try{impl_->jobs.push_back(key);}catch(...){cells.erase(entry);throw;}
            impl_->cv.notify_one();
            return 0;
        }
        i->second.stamp=++impl_->stamp;
        mesh=i->second.mesh;
    }
    return mesh?mesh->path(a,b,out,cap):0; // only the main-thread caller queries Detour
}
}
