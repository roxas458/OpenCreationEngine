// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/core.hpp"
#include "oce/bridge.h"
#include "components/esm/format.hpp"
#include <array>
#include <bit>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <memory>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif
#ifdef OCE_WITH_RECAST
#include <Recast.h>
#endif
#ifdef OCE_WITH_NIFLY
#include <NifFile.hpp>
#endif
namespace {
class Bridge {
#ifdef _WIN32
    HMODULE handle_;
#else
    void* handle_;
#endif
public:
    explicit Bridge(const std::filesystem::path& path) {
        const auto absolute = std::filesystem::absolute(path);
#ifdef _WIN32
        // Invalid images or missing dependent DLLs must not open modal Windows dialogs.
        DWORD old_mode=0;
        if(!SetThreadErrorMode(SEM_FAILCRITICALERRORS|SEM_NOOPENFILEERRORBOX,&old_mode))
            throw std::runtime_error("Cannot configure noninteractive DLL loading");
        handle_ = LoadLibraryExW(absolute.c_str(),nullptr,
            LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
        const auto error=GetLastError();
        SetThreadErrorMode(old_mode,nullptr);
        if(!handle_) throw std::runtime_error("Cannot load Rust bridge: Win32 error "+std::to_string(error));
#else
        handle_ = dlopen(absolute.c_str(), RTLD_NOW | RTLD_LOCAL);
#endif
        if (!handle_) throw std::runtime_error("Cannot load Rust bridge");
    }
    Bridge(const Bridge&) = delete;
    Bridge& operator=(const Bridge&) = delete;
    ~Bridge() {
#ifdef _WIN32
        FreeLibrary(handle_);
#else
        dlclose(handle_);
#endif
    }
    template<class T> T symbol(const char* name) {
#ifdef _WIN32
        auto p = GetProcAddress(handle_, name);
#else
        auto p = dlsym(handle_, name);
#endif
        if (!p) throw std::runtime_error("Missing bridge symbol");
        return reinterpret_cast<T>(p);
    }
};
}
namespace oce {
Game parse_game(std::string_view n) {
    if(n=="morrowind") return Game::morrowind;
    if(n=="oblivion") return Game::oblivion;
    if(n=="fallout3") return Game::fallout3;
    if(n=="new-vegas") return Game::new_vegas;
    if(n=="skyrim") return Game::skyrim;
    if(n=="skyrim-se") return Game::skyrim_se;
    if(n=="fallout4") return Game::fallout4;
    throw std::invalid_argument("Unknown game profile");
}
std::uint32_t header_size(Game g) {
    switch(g) {
    case Game::morrowind: return 16;
    case Game::oblivion: return 20;
    case Game::fallout3: case Game::new_vegas: case Game::skyrim:
    case Game::skyrim_se: case Game::fallout4: return 24;
    }
    throw std::invalid_argument("Invalid game profile");
}
void check_format(Game g, std::span<const unsigned char> b) {
    static_assert(std::endian::native==std::endian::little, "OpenMW format reader requires little endian");
    if(b.size()<header_size(g)) throw std::runtime_error("Truncated header");
    std::string tag(reinterpret_cast<const char*>(b.data()),4);
    // Actual OpenMW implementation; explicit game profile avoids ambiguous TES4 family.
    auto fmt=ESM::parseFormat(tag);
    if(fmt!=(g==Game::morrowind?ESM::Format::Tes3:ESM::Format::Tes4))
        throw std::runtime_error("Plugin format does not match profile");
}
Header inspect_plugin(Game g, const std::filesystem::path& path, const std::filesystem::path& lib) {
    std::ifstream in(path,std::ios::binary|std::ios::ate);
    if(!in) throw std::runtime_error("Cannot open plugin");
    const auto length=in.tellg();
    const auto h=header_size(g);
    if(length<static_cast<std::streamoff>(h)) throw std::runtime_error("Truncated header");
    in.seekg(0);
    std::array<unsigned char,24> b{};
    if(!in.read(reinterpret_cast<char*>(b.data()),h)) throw std::runtime_error("Cannot read header");
    check_format(g,{b.data(),h});
    Bridge bridge(lib);
    auto version=bridge.symbol<decltype(&oce_abi_version)>("oce_abi_version");
    auto inspect=bridge.symbol<decltype(&oce_plugin_header)>("oce_plugin_header");
    if(version()!=1) throw std::runtime_error("Unsupported bridge ABI");
    auto result=inspect(b.data(),h,h);
    if(result>>32) throw std::runtime_error("Rust bridge rejected header");
    auto payload=static_cast<std::uint32_t>(result);
    if(static_cast<std::uint64_t>(length)-h<payload)
        throw std::runtime_error("Record extends past end of file");
    return {h,payload};
}
#ifdef OCE_WITH_RECAST
int navigation_smoke() {
    rcContext context(false);
    const float vertices[]={0,0,0, 0,0,4, 4,0,4, 4,0,0};
    const int triangles[]={0,1,2,0,2,3};
    const float lo[]={0,-1,0}, hi[]={4,2,4};
    int width=0,depth=0;
    rcCalcGridSize(lo,hi,0.25f,&width,&depth);
    std::unique_ptr<rcHeightfield,decltype(&rcFreeHeightField)> field(rcAllocHeightfield(),rcFreeHeightField);
    std::unique_ptr<rcCompactHeightfield,decltype(&rcFreeCompactHeightfield)> compact(rcAllocCompactHeightfield(),rcFreeCompactHeightfield);
    if(!field||!compact||!rcCreateHeightfield(&context,*field,width,depth,lo,hi,0.25f,0.1f))
        throw std::runtime_error("Recast heightfield creation failed");
    unsigned char areas[2]={};
    rcMarkWalkableTriangles(&context,45.f,vertices,4,triangles,2,areas);
    if(!rcRasterizeTriangles(&context,vertices,4,triangles,areas,2,*field)||
       !rcBuildCompactHeightfield(&context,2,1,*field,*compact))
        throw std::runtime_error("Recast rasterization failed");
    return compact->spanCount;
}
#endif
#ifdef OCE_WITH_NIFLY
bool inspect_nif(const std::filesystem::path& path) {
    nifly::NifFile nif;
    return nif.Load(path)==0 && nif.IsValid();
}
#endif
}
