// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/world.hpp"
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>
namespace oce {
namespace fs=std::filesystem;
static void validate(Vec3 p) {
    if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))
        throw std::invalid_argument("Non-finite position");
}
EntityId World::spawn(Vec3 p,std::string resource) {
    validate(p);
    if(next_==std::numeric_limits<EntityId>::max()) throw std::overflow_error("Entity IDs exhausted");
    const auto id=next_;
    entities_.emplace(id,Entity{id,p,std::move(resource)});
    ++next_;
    return id;
}
void World::move(EntityId id,Vec3 p) { validate(p); entities_.at(id).position=p; }
const Entity& World::get(EntityId id) const {return entities_.at(id);}
bool World::remove(EntityId id) {return entities_.erase(id)!=0;}
Resources::Resources(const fs::path& root):root_(fs::canonical(root)) {
    if(!fs::is_directory(root_)) throw std::invalid_argument("Resource root is not a directory");
}
fs::path Resources::resolve(const fs::path& relative) const {
    if(relative.empty()||relative.has_root_path()) throw std::invalid_argument("Expected relative resource");
    for(const auto& part:relative)
        if(part=="..") throw std::invalid_argument("Resource traversal rejected");
    auto resolved=fs::canonical(root_/relative);
    auto a=root_.begin(), b=resolved.begin();
    for(;a!=root_.end();++a,++b)
        if(b==resolved.end()||*a!=*b) throw std::invalid_argument("Resource escaped root");
    if(!fs::is_regular_file(resolved)) throw std::invalid_argument("Resource is not a regular file");
    return resolved;
}
}
