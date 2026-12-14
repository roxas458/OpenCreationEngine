// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "oce/world.hpp"
#include <array>
#include <optional>
#include <vector>
#include <span>
namespace oce {
using FormId=std::uint32_t;
struct Worldspace {FormId id; std::string editor_id;};
struct RecordCount {std::string type; std::uint64_t count;};
struct Reference {
    FormId id,base;
    Vec3 creation_position,creation_rotation;
    double scale;
    std::string model;
    std::uint32_t header_flags;
};
struct CellData {
    FormId id,worldspace;
    int grid_x,grid_y;
    std::optional<std::array<double,1089>> heights;
    std::vector<Reference> references;
};
std::array<double,1089> decode_land(std::span<const unsigned char> bytes);
Vec3 creation_to_runtime(Vec3 p);
std::vector<Worldspace> list_worldspaces(const std::filesystem::path& pack);
std::vector<RecordCount> record_counts(const std::filesystem::path& pack);
CellData load_cell(const std::filesystem::path& pack,FormId world,int x,int y);
CellData load_cell_header(const std::filesystem::path& pack,FormId world,int x,int y);
struct LandCell {int x,y;};
std::vector<LandCell> list_land_cells(const std::filesystem::path& pack,FormId world);
World instantiate_cell(const CellData& cell);
void preview_cell(const CellData& cell);
}
