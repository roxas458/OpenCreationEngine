// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/mesh.hpp"
#include <NifFile.hpp>
#include <stdexcept>
#include <cmath>
namespace oce {
std::vector<MeshShape> read_nif_geometry(const std::filesystem::path& path){
    nifly::NifFile nif;
    if(nif.Load(path)!=0||!nif.IsValid())throw std::runtime_error("NIF load failed");
    std::vector<MeshShape> result;
    std::size_t total=0,total_triangles=0;
    for(auto* shape:nif.GetShapes()){
        std::vector<nifly::Vector3> verts;
        std::vector<nifly::Triangle> tris;
        if(!shape||!nif.GetVertsForShape(shape,verts)||!shape->GetTriangles(tris)||verts.empty()||tris.empty())continue;
        if(verts.size()>2000000-total||tris.size()>4000000-total_triangles)
            throw std::runtime_error("NIF geometry limit exceeded");
        total+=verts.size();total_triangles+=tris.size();
        MeshShape out;
        out.vertices.reserve(verts.size());out.triangles.reserve(tris.size());
        for(const auto& v:verts){
            if(!std::isfinite(v.x)||!std::isfinite(v.y)||!std::isfinite(v.z))throw std::runtime_error("Invalid NIF vertex");
            out.vertices.push_back({v.x,v.z,-v.y});
        }
        for(const auto& t:tris){
            if(t.p1>=verts.size()||t.p2>=verts.size()||t.p3>=verts.size())throw std::runtime_error("Invalid NIF triangle");
            out.triangles.push_back({t.p1,t.p2,t.p3});
        }
        result.push_back(std::move(out));
    }
    if(result.empty())throw std::runtime_error("No supported NIF triangle geometry");
    return result;
}
}
