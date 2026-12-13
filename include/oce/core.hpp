// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <filesystem>
#include <span>
#include <string_view>
namespace oce {
enum class Game : std::uint32_t { morrowind=1, oblivion=2, fallout3=3, new_vegas=4, skyrim=5, skyrim_se=6, fallout4=7 };
struct Header { std::uint32_t header_bytes; std::uint32_t payload_bytes; };
Game parse_game(std::string_view name);
std::uint32_t header_size(Game game);
void check_format(Game game, std::span<const unsigned char> bytes);
Header inspect_plugin(Game game, const std::filesystem::path& plugin,
                      const std::filesystem::path& bridge);
#ifdef OCE_WITH_RECAST
int navigation_smoke();
#endif
#ifdef OCE_WITH_NIFLY
bool inspect_nif(const std::filesystem::path& path);
#endif
}
