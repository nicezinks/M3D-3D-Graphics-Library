# Build and link

M3D is built directly from its C files. There are no build scripts in the repository. Run the commands from the project root.

## Windows x64 with MinGW

Install GCC from MSYS2 UCRT64 if it is not already installed.

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc
```

Open **Windows CMD** with `C:\msys64\ucrt64\bin` in `PATH`. Then run:

```cmd
if not exist .build mkdir .build
if not exist dist mkdir dist
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -fvisibility=hidden -DM3D_BUILD -Iinclude -shared src\core\m3d_core.c src\core\m3d_shapes.c src\graphics\m3d_graphics.c src\graphics\m3d_gpu_gl.c src\assets\m3d_obj.c src\assets\m3d_image.c -Wl,--dynamicbase,--nxcompat -Wl,--out-implib,.build/libm3d.dll.a -static-libgcc -o dist\m3d.dll -lm
```

The runtime output is `dist\m3d.dll`. Core, graphics, image loading and OBJ loading are all inside that DLL. There is no `m3d_core.dll` or `m3d_graphics.dll`.

MinGW needs an import library when an application links to a DLL by name. The command writes it to `.build\libm3d.dll.a`. It is only a linker input. Do not put it next to a released application. The only M3D runtime file is `m3d.dll`.

### Build and run the C example

```cmd
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude examples\demo_c.c .build\libm3d.dll.a -static-libgcc -o .build\demo_c.exe
copy /Y dist\m3d.dll .build\m3d.dll
pushd .build
demo_c.exe
popd
```

It renders four meshes with CPU PBR shading. It uses an albedo map, a normal map, one directional light, one point light and a 512 by 512 directional shadow map. It then draws a 2D HUD and saves `m3d_c_demo.bmp` beside the executable.

### Build and run the C++ example

```cmd
g++ -std=c++11 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude examples\demo_cpp.cpp .build\libm3d.dll.a -static-libgcc -static-libstdc++ -o .build\demo_cpp.exe
copy /Y dist\m3d.dll .build\m3d.dll
pushd .build
demo_cpp.exe
popd
```

The C++ example uses the RAII wrappers from `m3d.hpp`. It renders three meshes and saves `m3d_cpp_demo.bmp` beside the executable.

## Linux x86-64

Build the shared library:

```sh
mkdir -p .build dist
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -fPIC -fvisibility=hidden -DM3D_BUILD -Iinclude -shared src/core/m3d_core.c src/core/m3d_shapes.c src/graphics/m3d_graphics.c src/graphics/m3d_gpu_gl.c src/assets/m3d_obj.c src/assets/m3d_image.c -Wl,--no-undefined -o dist/libm3d.so -lm
```

Build and run the C example:

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude examples/demo_c.c -Ldist -Wl,-rpath,'$ORIGIN/../dist' -lm3d -lm -o .build/demo_c
(cd .build && ./demo_c)
```

Build and run the C++ example:

```sh
g++ -std=c++11 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude examples/demo_cpp.cpp -Ldist -Wl,-rpath,'$ORIGIN/../dist' -lm3d -lm -o .build/demo_cpp
(cd .build && ./demo_cpp)
```

Each example writes its BMP in the current working directory. The commands above run from `.build` so the output stays beside the executable. The shared library is `dist/libm3d.so`.

## Link your own app

Include `m3d.h` in C or C++. For the optional C++ wrappers include `m3d.hpp` as well.

On Windows, link your object files with `.build/libm3d.dll.a` and keep `m3d.dll` beside the application executable. The import library is not a runtime dependency.

On Linux, link with `-L/path/to/m3d/dist -lm3d`. Make sure the dynamic loader can find `libm3d.so`, for example with an rpath or `LD_LIBRARY_PATH`.

## OpenGL runtime

The OpenGL renderer resolves functions from the current context through the callback in `M3D_GpuRendererDesc`. M3D does not link a separate GL loader or ship another GL DLL. Your application must create and own an OpenGL 3.3 core context. The graphics driver and the platform OpenGL implementation are system requirements when the GPU renderer is used.

The CPU renderer does not need an OpenGL context.
