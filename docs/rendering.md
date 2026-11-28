# Rendering and shaders

M3D has two renderers, CPU and OpenGL 3.3 core

They use the same mesh data idea, but they are separate render paths and do not have identical features

Use the CPU renderer when you need its framebuffer, directional shadows or 2D drawing, use the OpenGL renderer when your app already has a working OpenGL 3.3 core context

## CPU renderer

The CPU renderer draws into an internal framebuffer, each pixel is stored as packed `0xAARRGGBB`

The triangle pipeline clips against the homogeneous view frustum before perspective division, interpolates vertex attributes and UVs with perspective correction, and uses a depth buffer

It also supports backface culling, alpha blending and wireframe mode

### Shading modes

`M3D_SHADE_UNLIT`

Uses the material base color and emission, it does not use scene lights

`M3D_SHADE_LAMBERT`

Uses diffuse lighting, one directional light and up to eight point lights

`M3D_SHADE_PBR`

Uses direct Cook-Torrance lighting, with a GGX normal distribution, Schlick Fresnel and Schlick-GGX geometry

The PBR path also has two extra material layers

- Clearcoat, a second GGX specular lobe
- Sheen, using a Charlie distribution with Neubelt visibility

These are direct-light calculations, the ambient part is only a small directional color approximation, it is not an environment map or image-based lighting

### Maps

The material can use three maps

| Map | What it does |
|---|---|
| Albedo | Base color for the surface |
| Normal | Tangent-space normal detail |
| ORM | Red = occlusion, green = roughness, blue = metallic |

Use `m3d_texture_create` or `m3d_texture_load` for regular color textures

Use `m3d_texture_create_linear` for data maps such as normal and ORM, so their values are not treated as sRGB color

M3D generates mip levels when a CPU texture is created

### Texture filtering

The CPU renderer has four filtering modes

- `M3D_FILTER_NEAREST`, nearest texel
- `M3D_FILTER_LINEAR`, bilinear filtering
- `M3D_FILTER_TRILINEAR`, blends between mip levels
- `M3D_FILTER_ANISOTROPIC_4X`, samples four positions along the main UV footprint

The 4x mode is an approximation implemented by the CPU, it is not hardware anisotropic filtering

### Lights

A CPU renderer has one directional light and up to eight point-light slots

A point light has a world-space position, RGB color, intensity and range, setting a slot replaces the old light in that slot

Use `m3d_renderer_clear_point_lights` to clear all point lights

Unlit materials ignore lights, Lambert and PBR use them

### Directional shadows

Only the CPU renderer has the built-in shadow map in this version

The app provides the light view-projection matrix and tells M3D when to update the map

```c
m3d_renderer_shadow_begin(renderer, light_view_projection, 512);

m3d_renderer_shadow_draw_mesh(renderer, mesh_a, &transform_a);
m3d_renderer_shadow_draw_mesh(renderer, mesh_b, &transform_b);

m3d_renderer_shadow_end(renderer);
```

Call the shadow pass outside the regular frame, then draw the scene normally

The map size must be between 32 and 2048 pixels per side, filtering uses a 3x3 percentage-closer filter

There are no cascaded shadows or point-light shadow maps, the shadow pass is manual, render it again when the light matrix or shadow casters change

### 2D drawing and output

The CPU renderer can draw lines, rectangles, circles and bitmap text over the framebuffer

These 2D functions do not write to the 3D depth buffer, the built-in font is ASCII-oriented and intended for simple HUD text

Use `m3d_renderer_get_pixels` to read the framebuffer, or save it with `m3d_renderer_save_bmp` and `m3d_renderer_save_ppm`

`m3d_renderer_get_stats` returns counters such as draw calls, submitted triangles, drawn triangles, culled triangles and pixels written

## OpenGL renderer

The GPU renderer targets OpenGL 3.3 core and uses GLSL 3.30 shaders embedded in `src/graphics/m3d_gpu_gl.c`

The shader source is part of M3D, it is not loaded from external files and does not use a third-party shader package

The vertex shader transforms positions and normals, the normal matrix is calculated once per draw on the CPU

The fragment shader uses direct GGX PBR, Schlick Fresnel, clearcoat and Charlie sheen, it supports one directional light, up to eight point lights and the same three material map types

The output path applies an ACES-style tone curve and converts the result to sRGB

### GPU texture color space

Set `linear_data` to `0` when creating a color texture, M3D uses an sRGB internal format

Set `linear_data` to `1` for normal maps, ORM maps and other numeric data, those textures use a linear format

### What the GPU path does not have

The OpenGL renderer does not currently provide

- Shadow mapping
- Image-based lighting or environment reflections
- A BRDF lookup texture
- CPU framebuffer access
- 2D shapes or bitmap text
- A window, input handling or buffer swapping

Its ambient term is an approximation, it does not replace environment lighting

### Context and GL state

M3D does not create or own the OpenGL context

Your app must create an OpenGL 3.3 core context, make it current and pass a function resolver in `M3D_GpuRendererDesc`

`m3d_gpu_renderer_create` compiles and links the embedded shaders, on failure check `m3d_get_last_error()` for the compiler or linker log

Call `m3d_gpu_renderer_begin_frame` before drawing and `m3d_gpu_renderer_end_frame` when you are done

M3D saves the GL state it changes at the start of the frame and restores it at the end, while the frame is active M3D owns the viewport, depth, culling, blend, polygon, texture, program and vertex-array state it uses

Do not insert unrelated host OpenGL drawing between `begin_frame` and `end_frame`

M3D does not swap the window buffers, your app still has to present the frame

GPU meshes and textures belong to the renderer and context that created them, destroy those resources before destroying the GPU renderer or releasing the context

Negative scale is supported, M3D adjusts front-face winding for the draw so backface culling keeps the expected side visible

## Defaults

`m3d_material_init` and `m3d_gpu_material_init` start with

- White base color
- Roughness `0.7`
- Metallic `0`
- Opacity `1`
- No emission
- No maps
- Clearcoat `0`
- Sheen `0`

A new CPU renderer starts in Lambert mode, with nearest filtering, ambient intensity `0.25` and directional intensity `0.9`

A new GPU renderer starts with ambient intensity `0.25` and a white directional light with intensity `1.0`

Set the values yourself when a scene depends on a specific look
