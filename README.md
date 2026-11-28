# M3D 0.1.5

M3D 0.1.5 is a C11 3D library with a small C++11 header for move-only handles. Keep the header and shared library from the same release together. It has a CPU renderer and an OpenGL 3.3 core renderer. Both can use meshes created through the public C API, but they use separate material structures and do not have the same feature set.

The library does not open a window or read input. Your app owns the window and the event loop. With the CPU renderer you present the framebuffer yourself. With the OpenGL renderer you create the context and give M3D a function resolver.

## What it does

- Builds and edits meshes with positions, normals, UVs and vertex colors
- Creates cubes, planes, spheres, cylinders, cones and toruses
- Loads the supported OBJ mesh subset
- Loads uncompressed BMP and binary PPM images
- Manages cameras, transforms, materials and simple scenes
- Rasterizes triangles on the CPU with clipping, perspective-correct interpolation and a depth buffer
- Uses unlit, Lambert or Cook-Torrance PBR shading on the CPU
- Uses direct GGX PBR lighting in the CPU and OpenGL renderers
- Supports albedo, tangent-space normal and ORM maps
- Supports clearcoat and sheen in both PBR paths
- Supports one directional light and eight point-light slots
- Renders a directional shadow map in the CPU renderer
- Draws lines, rectangles, circles and bitmap text in the CPU renderer
- Exposes framebuffer pixels and can save BMP or PPM output

The OpenGL shaders are part of the M3D source and are compiled when a GPU renderer is created. They are not loaded from external shader files. The CPU shadow map and 2D drawing are CPU features. The OpenGL path does not currently provide shadow mapping, text drawing or image-based lighting.

## Build

There are no build scripts in this repository. The full compile commands are in [docs/build.md](docs/build.md).

### Windows x64

Use GCC from MSYS2 UCRT64. Run these commands in **Windows CMD** from the project root.

```cmd
if not exist .build mkdir .build
if not exist dist mkdir dist
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -fvisibility=hidden -DM3D_BUILD -Iinclude -shared src\core\m3d_core.c src\core\m3d_shapes.c src\graphics\m3d_graphics.c src\graphics\m3d_gpu_gl.c src\assets\m3d_obj.c src\assets\m3d_image.c -Wl,--dynamicbase,--nxcompat -Wl,--out-implib,.build/libm3d.dll.a -static-libgcc -o dist\m3d.dll -lm
```

The M3D runtime file is `dist\m3d.dll`. The MinGW import library is kept in `.build` only so apps can link to the DLL. It is not another runtime DLL.

### Linux x86-64

```sh
mkdir -p .build dist
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -fPIC -fvisibility=hidden -DM3D_BUILD -Iinclude -shared src/core/m3d_core.c src/core/m3d_shapes.c src/graphics/m3d_graphics.c src/graphics/m3d_gpu_gl.c src/assets/m3d_obj.c src/assets/m3d_image.c -Wl,--no-undefined -o dist/libm3d.so -lm
```

The output is `dist/libm3d.so`.

## The examples

`examples/demo_c.c` is a full C example. It creates a floor, cube, sphere and torus. It uploads an albedo map and a tangent-space normal map. It sets PBR materials and lights. Then it renders a 512 by 512 directional shadow map, draws a small HUD and saves `m3d_c_demo.bmp`.

`examples/demo_cpp.cpp` builds a similar scene through the move-only wrappers in `m3d.hpp`. The wrappers release their C handles when they leave scope. It saves `m3d_cpp_demo.bmp`.

Both examples print what they rendered and where they saved the image. See [docs/build.md](docs/build.md) for commands to compile and run them.

## Screenshots

These are renders made with M3D.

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
- [Build and link commands](docs/build.md)
- [Rendering and shaders](docs/rendering.md)
- [Meshes and image formats](docs/formats.md)
- [Memory and ownership](docs/ownership.md)
- [Limits and unsupported features](docs/limits.md)

## Current scope

M3D is a graphics library, not a complete game engine. It has no window manager, input system, audio engine, physics engine, animation system, glTF importer or asset database. The OBJ and image loaders only accept the formats listed in the docs.

The CPU PBR renderer uses direct lighting and an ambient approximation. The OpenGL renderer uses its own GLSL 3.30 direct-lighting path. Neither renderer has image-based lighting or a BRDF lookup texture. The OpenGL renderer needs a current host-owned OpenGL 3.3 core context.

The source has been built and exercised on Linux with GCC and Clang. The OpenGL shader was compiled and drawn through a Mesa OpenGL 3.3 core context. The Windows command targets MSYS2 UCRT64 and still needs a native Windows build to certify that platform.
