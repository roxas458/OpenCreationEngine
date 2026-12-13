// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "oce/game_data.hpp"
#include <string_view>
namespace oce {
void render_skyrim(const std::filesystem::path& renderer,const std::filesystem::path& converter,
    const std::filesystem::path& pack,FormId world,int x,int y,std::string_view profile,
    const std::filesystem::path& report={});
}
