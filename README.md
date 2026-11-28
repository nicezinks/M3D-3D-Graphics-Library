# M3D

M3D is a small 3D graphics library written in C11, with a C API and optional C++11 wrappers

It has two renderers, one runs on the CPU and writes to its own framebuffer, the other uses OpenGL 3.3 core and the GLSL shaders included in the library

You handle the window, input and event loop, M3D handles the graphics work

## What is in it

- Vector and matrix math, transforms and perspective cameras
- Mesh creation, editing, cloning and merging
- Built-in cube, plane, sphere, cylinder, cone and torus meshes
- OBJ mesh loading, with the supported subset listed in the docs
- BMP and binary PPM image loading
- Scenes with object names, IDs, transforms, materials and visibility
- CPU rasterization, clipping, depth buffer, culling, blending and wireframe
- Unlit, Lambert and direct Cook-Torrance PBR shading on the CPU
- Direct GGX PBR shading in the OpenGL renderer
- Albedo, tangent-space normal and ORM maps
- Clearcoat and sheen material layers
- One directional light and up to eight point lights
- Directional shadow maps in the CPU renderer
- CPU 2D lines, rectangles, circles and bitmap text
- Framebuffer access, render stats and BMP/PPM output
- Move-only C++ wrappers for meshes, textures, scenes and the CPU renderer

The two renderers share mesh data, but they do not expose the exact same features, check [rendering.md](docs/rendering.md) before choosing one

## What it does not do

M3D is a graphics library, not a full game engine

It does not create windows, read keyboard or mouse input, play audio, simulate physics, animate skeletons or import glTF files

The OpenGL renderer does not have shadow maps, 2D drawing or image-based lighting, the CPU renderer has its own limits too

See [limits.md](docs/limits.md) for the full list, including details about supported files

## Current development

M3D is still a work in progress. The current codebase is focused on the rendering layer and the systems around it: mesh generation and loading, scenes, materials, textures, CPU rasterization, PBR shading, lighting, directional shadows and the OpenGL 3.3 renderer

The C API is the main interface, while `m3d.hpp` provides wrappers for selected resource types. Window creation, input and the application event loop remain the responsibility of the program using M3D

## Build

There are no build scripts in this repository, the commands are kept in one place so you can see exactly what gets compiled

- [Windows and Linux build commands](docs/build.md)

### Windows x64

Use GCC from MSYS2 UCRT64, open Windows CMD with `C:\msys64\ucrt64\bin` in `PATH`, then run the commands from `docs/build.md`

The output is `dist\m3d.dll`, MinGW also creates `.build\libm3d.dll.a` for linking, that import library is not another runtime DLL

### Linux x86-64

Build with GCC or a compatible C compiler, the output is `dist/libm3d.so`

## Quick start

This example creates a cube and releases it, it uses the public C API

```c
#include "m3d.h"
#include <stdio.h>

int main(void) {
    M3D_Mesh *mesh = NULL;
    M3D_Status status = m3d_mesh_create_cube(1.0f, &mesh);

    if (status != M3D_OK) {
        fprintf(stderr, "M3D: %s, %s\n",
                m3d_status_string(status),
                m3d_get_last_error());
        return 1;
    }

    printf("M3D %s, cube created\n", m3d_version_string());

    m3d_mesh_destroy(mesh);
    return 0;
}
```

A create or load function gives you a handle, keep it while you use it and destroy it with the matching function when you are done

## Examples

`examples/demo_c.c` builds a small scene with a floor, cube, sphere and torus, then renders it with CPU PBR, texture maps, lights, a directional shadow map and a 2D HUD

`examples/demo_cpp.cpp` builds a similar scene using the C++ wrappers, which release their handles automatically when they leave scope

Both examples save a BMP image, the build and run commands are in [build.md](docs/build.md)

## Screenshots

The five captures below were rendered directly with M3D's CPU renderer through the library API. They show features that are implemented in this repository, not mockups or renders from another 3D tool

These images show the CPU path only. The OpenGL 3.3 renderer is a separate path with a different feature set, see [rendering.md](docs/rendering.md) for the differences

<p align="center">
  <img src="screenshots/cpu_pbr_c.png" width="49%" alt="M3D C example using CPU PBR shading, textures and lighting">
  <img src="screenshots/cpu_pbr_cpp.png" width="49%" alt="M3D C++ wrapper example rendered with the CPU renderer">
</p>
<p align="center">
  <img src="screenshots/cpu_wireframe.png" width="49%" alt="M3D CPU renderer in wireframe mode">
  <img src="screenshots/pbr_material_study.png" width="49%" alt="M3D PBR material study showing different roughness and metallic values">
</p>
<p align="center">
  <img src="screenshots/procedural_geometry.png" width="49%" alt="M3D generated cube, sphere, cylinder, cone and torus with a textured floor">
</p>

The C example shows PBR shading with albedo and normal maps, directional and point lighting, a directional shadow map and a 2D overlay. The C++ example demonstrates the wrapper API, while the other captures show wireframe rendering, material parameters and procedural mesh creation

### Earlier scene samples

<p align="center">
  <img src="screenshots/stairwell_01.png" width="49%" alt="M3D stairwell render from above">
  <img src="screenshots/stairwell_02.png" width="49%" alt="M3D stairwell render looking upward">
</p>
<p align="center">
  <img src="screenshots/stairwell_03.png" width="49%" alt="M3D stairwell render looking down">
  <img src="screenshots/material_samples.png" width="49%" alt="M3D material and mesh sample scene">
</p>
<p align="center">
  <img src="screenshots/low_poly_landscape.png" width="49%" alt="M3D low poly landscape">
  <img src="screenshots/tic_tac_toe.png" width="49%" alt="M3D tic tac toe scene">
</p>

## Docs

- [API reference](docs/api-reference.md)
- [Build and link](docs/build.md)
- [Rendering and shaders](docs/rendering.md)
- [Mesh and image formats](docs/formats.md)
- [Memory and ownership](docs/ownership.md)
- [Limits and unsupported features](docs/limits.md)

## Small notes

- Keep `m3d.h` and the shared library from the same release together
- The C API is the main API, the C++ header only wraps a few resource handles
- The CPU and GPU materials are separate structs, do not mix their texture pointers
- The host application owns the window and, when using OpenGL, the GL context
- Check every returned `M3D_Status`, the detailed error text is available through `m3d_get_last_error()`

The source has been built and exercised on Linux with GCC and Clang, and the embedded OpenGL shader has been compiled and drawn through a Mesa OpenGL 3.3 core context

The Windows build command targets MSYS2 UCRT64, a native Windows build is still needed to certify that platform
