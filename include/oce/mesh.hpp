// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "oce/world.hpp"
#include <vector>
#include <array>
namespace oce {
struct MeshShape {std::vector<Vec3> vertices;std::vector<std::array<std::uint32_t,3>> triangles;};
#ifdef OCE_WITH_NIFLY
std::vector<MeshShape> read_nif_geometry(const std::filesystem::path& file);
#endif
}
