# Build and link

The project does not ship build scripts, use the commands below from the project root

You need GCC for the C library, G++ is only needed for the C++ example

## Windows x64, MSYS2 UCRT64

Install GCC from the MSYS2 UCRT64 terminal

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc
```

Open **Windows CMD**, make sure `C:\msys64\ucrt64\bin` is in `PATH`, then go to the M3D folder

Create the output folders

```cmd
if not exist .build mkdir .build
if not exist dist mkdir dist
```

Build the library

```cmd
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -fvisibility=hidden -DM3D_BUILD -Iinclude -shared src\core\m3d_core.c src\core\m3d_shapes.c src\graphics\m3d_graphics.c src\graphics\m3d_gpu_gl.c src\assets\m3d_obj.c src\assets\m3d_image.c -Wl,--dynamicbase,--nxcompat -Wl,--out-implib,.build/libm3d.dll.a -static-libgcc -o dist\m3d.dll -lm
```

The runtime library is `dist\m3d.dll`

MinGW also writes `.build\libm3d.dll.a`, that file is only used by the linker when an application links against the DLL, it does not need to sit beside your finished application

### Build the C example

```cmd
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude examples\demo_c.c .build\libm3d.dll.a -static-libgcc -o .build\demo_c.exe
copy /Y dist\m3d.dll .build\m3d.dll
pushd .build
demo_c.exe
popd
```

The example writes `m3d_c_demo.bmp` into `.build`

You can pass another output path as the first argument

```cmd
.build\demo_c.exe output.bmp
```

### Build the C++ example

```cmd
g++ -std=c++11 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude examples\demo_cpp.cpp .build\libm3d.dll.a -static-libgcc -static-libstdc++ -o .build\demo_cpp.exe
copy /Y dist\m3d.dll .build\m3d.dll
pushd .build
demo_cpp.exe
popd
```

It writes `m3d_cpp_demo.bmp` into `.build`

## Linux x86-64

Build the shared library

```sh
mkdir -p .build dist
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -fPIC -fvisibility=hidden -DM3D_BUILD -Iinclude -shared src/core/m3d_core.c src/core/m3d_shapes.c src/graphics/m3d_graphics.c src/graphics/m3d_gpu_gl.c src/assets/m3d_obj.c src/assets/m3d_image.c -Wl,--no-undefined -o dist/libm3d.so -lm
```

The runtime library is `dist/libm3d.so`

### Build and run the C example

```sh
gcc -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude examples/demo_c.c -Ldist -Wl,-rpath,'$ORIGIN/../dist' -lm3d -lm -o .build/demo_c
(cd .build && ./demo_c)
```

### Build and run the C++ example

```sh
g++ -std=c++11 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude examples/demo_cpp.cpp -Ldist -Wl,-rpath,'$ORIGIN/../dist' -lm3d -lm -o .build/demo_cpp
(cd .build && ./demo_cpp)
```

Both examples write their BMP files into `.build`

## Link M3D from your own app

Include `m3d.h` in C or C++, the C++ wrappers are optional and come from `m3d.hpp`

### Windows

Link your object files with `.build\libm3d.dll.a`, keep `m3d.dll` beside your application executable when you run it

The import library is needed at link time, the DLL is needed at runtime

### Linux

Link with `-L/path/to/M3D/dist -lm3d`

Make sure the dynamic loader can find `libm3d.so`, you can use an rpath or set `LD_LIBRARY_PATH`

## OpenGL setup

The CPU renderer does not need an OpenGL context

The GPU renderer does, your app must create an OpenGL 3.3 core context and make it current before calling `m3d_gpu_renderer_create`

Pass a `get_proc_address` callback through `M3D_GpuRendererDesc`, M3D uses it to resolve the OpenGL functions it needs

Keep that same context current while uploading meshes and textures, rendering and destroying GPU resources

M3D does not create a window, swap buffers or manage input, your application does those parts
