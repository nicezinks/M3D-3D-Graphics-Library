# Limits and unsupported features

This page is here to make the current scope clear, these are limits of the 0.1.5 code, not promises about a future version

## Renderer differences

| Feature | CPU | OpenGL 3.3 |
|---|---:|---:|
| Triangle rendering | Yes | Yes |
| Depth buffer | Yes | Yes |
| Backface culling | Yes | Yes |
| Alpha blending | Yes | Yes |
| Wireframe | Yes | Yes |
| Unlit shading | Yes | No separate unlit mode |
| Lambert shading | Yes | No separate Lambert mode |
| Direct PBR | Yes | Yes |
| Albedo map | Yes | Yes |
| Tangent-space normal map | Yes | Yes |
| ORM map | Yes | Yes |
| Clearcoat | Yes | Yes |
| Sheen | Yes | Yes |
| Directional light | Yes | Yes |
| Up to 8 point lights | Yes | Yes |
| Directional shadow map | Yes | No |
| Point-light shadows | No | No |
| 2D shapes | Yes | No |
| Bitmap text | Yes | No |
| CPU framebuffer access | Yes | No |

The CPU renderer has a manual directional shadow pass, the OpenGL renderer has no shadow mapping in this version

The OpenGL path uses direct lighting and a small ambient approximation, there is no IBL, environment map or BRDF lookup texture

## Not included

These systems are not part of M3D 0.1.5

- Window creation or window management
- Keyboard, mouse or controller input
- Audio playback or an audio mixer
- Physics simulation or collision response
- Skeletal animation, bones or animation blending
- Particle systems
- Terrain streaming or water simulation
- glTF, GLB, FBX, STL, PLY, 3DS or USD import
- MTL material loading
- Scene serialization or a project file format
- Asset database or automatic asset discovery
- GPU instancing API
- Cascaded shadow maps or point-light shadow maps
- Post-processing pipeline
- Image-based lighting or environment reflections
- GPU text and 2D overlay drawing

Use your own window and input library in the application, then pass the context and input-driven camera state to M3D as needed

## File format limits

The OBJ loader reads positions, UVs, normals and polygon faces, it does not import MTL files or preserve object/group hierarchy

The image loader accepts uncompressed 24/32-bit BMP and binary PPM P6 with max value 255

See [formats.md](formats.md) for exact loader limits and rejected formats

## Rendering limits

The CPU PBR renderer uses direct lighting with a simple ambient approximation, it is not a full image-based lighting setup

The CPU renderer has one directional shadow map, no cascades and no point-light shadows, the shadow pass must be submitted by the application

The OpenGL renderer uses the shaders embedded in `src/graphics/m3d_gpu_gl.c`, it does not load custom shader files or expose a shader editor API

The CPU bitmap font is ASCII-oriented, it is meant for basic HUD labels rather than full text layout

## Platform status

The source and examples have been built and exercised on Linux with GCC and Clang

The OpenGL shader has been compiled and drawn through a Mesa OpenGL 3.3 core context

The Windows build command targets MSYS2 UCRT64, but a native Windows build is still required before calling Windows support fully verified
