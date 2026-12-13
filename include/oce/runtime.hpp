// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "oce/world.hpp"
#include <memory>
namespace oce {
class Physics {
    struct Impl;
    std::unique_ptr<Impl> impl_;
public:
    Physics();
    ~Physics();
    Physics(const Physics&)=delete;
    Physics& operator=(const Physics&)=delete;
    Vec3 step();
    Vec3 position() const;
};
void audio_smoke(bool play=false);
void convert_skyrim(const std::filesystem::path& converter,const std::filesystem::path& data,
                    const std::filesystem::path& session,
                    const std::filesystem::path& plugins={});
}
