// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "oce/game_data.hpp"
#include <memory>
#include <span>
namespace oce {
// Cell-local runtime Y-up units: x in [0,4096], z in [-4096,0].
class TerrainNav {
    struct Impl;
    std::unique_ptr<Impl> impl_;
public:
    explicit TerrainNav(const std::array<double,1089>& heights);
    ~TerrainNav();
    TerrainNav(const TerrainNav&)=delete;
    TerrainNav& operator=(const TerrainNav&)=delete;
    unsigned path(const float* start,const float* goal,float* points,unsigned capacity) const;
};
class NavCache {
    struct Impl;
    std::unique_ptr<Impl> impl_;
public:
    explicit NavCache(std::filesystem::path pack);
    ~NavCache();
    unsigned path(FormId world,int x,int y,const float* start,const float* goal,float* points,unsigned capacity);
};
}
