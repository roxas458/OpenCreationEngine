// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
namespace oce {
struct Vec3 { double x=0,y=0,z=0; };
using EntityId=std::uint64_t;
struct Entity { EntityId id; Vec3 position; std::string resource; };
class World {
    std::map<EntityId,Entity> entities_;
    EntityId next_=1;
public:
    EntityId spawn(Vec3 position,std::string resource={});
    void move(EntityId id,Vec3 position);
    const Entity& get(EntityId id) const;
    bool remove(EntityId id);
    const auto& entities() const { return entities_; }
};
class Resources {
    std::filesystem::path root_;
public:
    explicit Resources(const std::filesystem::path& root);
    std::filesystem::path resolve(const std::filesystem::path& relative) const;
};
}
