# 0.3.0 Native runtime foundation

The new oce_runtime target links SDL3 (static), Jolt (static) and OpenAL Soft (shared) from the imported source trees. A synthetic SDL window presents a fixed-tick Jolt body over a floor, with its position written to the common World entity store. OpenAL's separate smoke command submits a short generated tone. These are native subsystem tests, not Skyrim rendering or gameplay.

World currently stores stable session-local entity IDs, finite positions and resource names; Resources resolves existing loose files under a canonical root. No archive mounting, record-to-entity mapping, mesh rendering, savegame support or NPC systems yet. No shared-memory FFI with Mudcrab yet.

The optional oce_converter target invokes the pinned Mudcrab Cargo build (Rust 1.98.1). The runtime invokes the actual converter executable with SDL process arguments, without a shell, and then runs converter check --full. A new session directory outside the Data tree is required. Failed sessions are retained for diagnosis. Only Skyrim conversion is exposed; other game profiles remain header-level. No actual retail conversion has been run.

## Build
Requires desktop CMake 3.20+, a compatible C++20 toolchain and platform SDKs. Rust is required for the existing bridge. The default runtime build is not yet validated. No automatic builds.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

For the converter configure -DOCE_BUILD_CONVERTER=ON, then build --target oce_converter. Its binary is under build/converter-cargo/release. On Windows run build/Release/oce_runtime.exe. Use --scene, --physics-smoke, --audio-smoke, or --convert-skyrim CONVERTER DATA NEW_SESSION. The parent of NEW_SESSION must already exist.

The audio CTest uses OpenAL Soft's null backend; it cannot establish audible output. The SDL scene needs an actual display. Neither this revision's full build nor the upstream converter build has been executed. GPL and LGPL obligations and all upstream notices apply; review binary packaging before distributing.
