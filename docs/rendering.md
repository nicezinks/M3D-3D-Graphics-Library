# Rendering and shaders

M3D has two renderers. They share mesh data and similar material values, but they are different implementations. Use the CPU renderer when you need the built-in framebuffer, directional shadows or 2D drawing. Use the OpenGL renderer when your app already owns an OpenGL 3.3 core context.

## CPU renderer

The CPU renderer writes packed `0xAARRGGBB` pixels into an internal framebuffer.

The triangle path clips against the homogeneous view frustum before perspective division. It uses perspective-correct interpolation for vertex attributes and UVs. The renderer supports a depth buffer, backface culling, alpha blending and wireframe mode. It keeps transformed mesh data for the duration of a draw and uses incremental edge functions when rasterizing triangles.

### Shading

The CPU renderer supports three modes:

- `M3D_SHADE_UNLIT` uses base color and emission without direct lighting.
- `M3D_SHADE_LAMBERT` uses diffuse lighting with one directional light and up to eight point lights.
- `M3D_SHADE_PBR` uses direct Cook-Torrance lighting with a GGX normal distribution, Schlick Fresnel and Schlick-GGX geometry.

The PBR path also has a layered clearcoat lobe using GGX and a sheen lobe using a Charlie distribution with Neubelt visibility. These are direct-light terms. The ambient part is a small directional color approximation. It is not environment lighting and does not replace image-based lighting.

PBR materials can use an albedo map, a tangent-space normal map and an ORM map. The ORM channels are occlusion in red, roughness in green and metallic in blue. Normal-map tangents are built from triangle positions and UV derivatives. Degenerate UVs fall back to the interpolated mesh normal.

`m3d_texture_create` and `m3d_texture_load` treat images as color textures. Use `m3d_texture_create_linear` for numeric data such as normal and ORM maps. The renderer generates mip levels when a texture is created.

CPU texture filtering modes are nearest, linear, trilinear and a 4x anisotropic approximation. The anisotropic mode samples four positions along the major UV footprint. It is not hardware anisotropic filtering.

### Lights

A renderer has one directional light and eight point-light slots. Point lights use world-space position, RGB color, intensity and range. Setting a slot replaces its previous value. Call `m3d_renderer_clear_point_lights` to clear all point lights.

Directional and point lights affect Lambert and PBR shading. Unlit shading does not use them. The CPU directional intensity is limited to 0 through 8. Point-light intensity is limited to 0 through 100000 and range must be greater than zero and no more than 1000000.

### Directional shadows

The CPU renderer has one directional shadow map. The application supplies the light view-projection matrix and controls when the map is updated.

1. Call `m3d_renderer_shadow_begin` outside a regular frame.
2. Submit each caster with `m3d_renderer_shadow_draw_mesh`.
3. Call `m3d_renderer_shadow_end` before drawing the scene.
4. Draw the regular scene. The renderer samples the current map during PBR shading.

The map size is between 32 and 2048 pixels per side. Filtering uses a 3 by 3 percentage-closer filter. Shadow visibility is kept at or above 0.25 in the current PBR pass. There are no cascades or point-light shadow maps. The shadow pass is not automatic. Render it again when the casters or light matrix change.

### 2D drawing

The CPU renderer can draw lines, rectangles, circles and text over the framebuffer. These functions do not write to the 3D depth buffer. The built-in bitmap font is ASCII-oriented and intended for simple HUD text.

Use `m3d_renderer_get_pixels` to read the framebuffer. Use `m3d_renderer_save_bmp` or `m3d_renderer_save_ppm` to write it to disk.

## OpenGL renderer

The GPU path targets OpenGL 3.3 core and contains its own GLSL 3.30 vertex and fragment shaders in `src/graphics/m3d_gpu_gl.c`. The shader source is embedded in the library. M3D does not read shader files or use a third-party shader package at runtime.

The vertex stage transforms positions and normals. The normal matrix is calculated once per draw on the CPU rather than inverting a matrix for every vertex. The fragment stage uses direct GGX PBR, Schlick Fresnel, clearcoat and Charlie sheen. It supports one directional light, up to eight point lights, albedo, tangent-space normal and ORM maps. It applies an ACES-style tone curve and an sRGB output conversion.

GPU textures created with `linear_data == 0` use an sRGB internal format for color data. Textures created with `linear_data == 1` use a linear format for normal, ORM and other data maps. The shader receives those samples in linear space.

The GPU renderer does not provide image-based lighting, a BRDF lookup texture, shadow mapping, text rendering, 2D overlays or the CPU framebuffer. The ambient term is a small approximation, not a reflection probe or environment map. Clearcoat and sheen are supported as direct-light lobes but do not add image-based reflections.

### Context and state

M3D does not create or own the OpenGL context. The host application must create an OpenGL 3.3 core context and make it current before `m3d_gpu_renderer_create`.

Pass a `get_proc_address` callback in `M3D_GpuRendererDesc`. It must return the function pointer for each requested OpenGL name. Keep the same context current for renderer creation, mesh and texture upload, drawing and resource destruction.

`m3d_gpu_renderer_create` compiles and links the embedded shaders. On failure it returns an error and puts the compiler or linker log in `m3d_get_last_error`.

`m3d_gpu_renderer_begin_frame` captures the GL state that M3D changes and then configures the context for the frame. During the frame, M3D owns the viewport, depth, culling, blend, polygon, texture, program and vertex-array state that it uses. Do not make unrelated host GL calls between `begin_frame` and `end_frame`. `m3d_gpu_renderer_end_frame` restores the saved state. It does not swap buffers or present the window.

Mesh upload restores the previous VAO and array-buffer bindings. Texture upload restores the active texture, previous texture binding, pixel-unpack buffer and pixel-unpack layout settings. Destroy GPU meshes and textures before destroying the GPU renderer and before releasing the host context.

Negative scale is supported. M3D adjusts the front-face winding for each draw so backface culling keeps the expected side visible.

## Defaults

`m3d_material_init` sets white base color, roughness 0.7, metallic 0, opacity 1, no emission, no maps, no clearcoat and no sheen. `m3d_gpu_material_init` uses the same visible defaults for GPU materials.

A new CPU renderer starts in Lambert mode with nearest texture filtering, ambient intensity 0.25 and directional intensity 0.9. A new GPU renderer starts with ambient intensity 0.25 and a white directional light with intensity 1.0. Set materials and lights explicitly when the scene depends on specific values.
