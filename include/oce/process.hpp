// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <filesystem>
#include <string>
#include <vector>
namespace oce {
std::string process_path(const std::filesystem::path& path);
void run_process(const std::vector<std::string>& args);
}
