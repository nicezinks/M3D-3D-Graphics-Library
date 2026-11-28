# API reference

The public C API is declared in `include/m3d.h`. Release 0.1.5 exports 113 `m3d_*` symbols. Use the header from the same release as the DLL or shared library. The header is the source of truth for exact parameter types and calling conventions. This page groups every exported function by what it does.

All create and load functions that return a handle write `NULL` to the output pointer before doing work. They return `M3D_OK` on success. Check the returned status before using the handle.

## Types

### Math

- `M3D_Vec2`, `M3D_Vec3` and `M3D_Vec4` store float vectors.
- `M3D_Mat4` stores a 4 by 4 column-major matrix.
- `M3D_Transform` stores position, Euler rotation in radians and scale. Rotation is applied X then Y then Z in the transform matrix composition.
- `M3D_Ray` stores an origin and direction.
- `M3D_AABB` stores minimum and maximum corners.
- `M3D_Camera` stores its position, target, up vector, perspective values, view matrix and projection matrix.

### Meshes

- `M3D_Vertex` stores position, normal, UV and RGBA vertex color.
- `M3D_Mesh` is an opaque owned mesh handle.
- `M3D_MeshInfo` reports vertex, index and triangle counts, bounds and normal availability.
- `M3D_RayHit` reports hit distance, triangle index, world-space hit position, barycentric coordinates and hit normal.

### Materials and scenes

- `M3D_Material` stores base color, roughness, metallic, opacity, emission, albedo map, normal map, ORM map, clearcoat and sheen.
- `M3D_Scene` is an opaque scene handle.
- `M3D_ObjectId` identifies an entry in a scene. Zero is reserved as `M3D_INVALID_OBJECT_ID`.
- `M3D_SceneObjectInfo` returns an entry's name, mesh, transform, material and visibility. Pointer fields are borrowed.

### Rendering

- `M3D_Renderer` is the CPU framebuffer renderer.
- `M3D_RendererDesc` sets the framebuffer size, clear color, depth test, backface culling, blending and wireframe defaults.
- `M3D_RendererStats` reports frame count, draw calls, triangle counts and written pixels.
- `M3D_PointLight` stores world-space position, RGB color, intensity and range.
- `M3D_Texture` is an opaque texture handle.
- `M3D_GpuRenderer`, `M3D_GpuMesh` and `M3D_GpuTexture` are OpenGL resource handles.
- `M3D_GpuRendererDesc` receives the host's GL function resolver and framebuffer settings.
- `M3D_GpuMaterial` stores GPU base color, roughness, metallic, opacity, emission, clearcoat, sheen and GPU texture references.

## Status values

| Value | Meaning |
|---|---|
| `M3D_OK` | The operation succeeded. |
| `M3D_ERROR_INVALID_ARGUMENT` | A required pointer or value is invalid. |
| `M3D_ERROR_OUT_OF_MEMORY` | An allocation failed. |
| `M3D_ERROR_INVALID_STATE` | The operation is not valid in the current state. |
| `M3D_ERROR_OUT_OF_RANGE` | A value exceeds an implementation limit. |
| `M3D_ERROR_IO` | A file operation failed. |
| `M3D_ERROR_CORRUPT_DATA` | Input data is truncated or malformed. |
| `M3D_ERROR_UNSUPPORTED` | The input or requested operation is not supported. |

## Version and errors

| Function | What it does |
|---|---|
| `m3d_version_string` | Returns the library version string. |
| `m3d_status_string` | Converts an `M3D_Status` value to a readable name. |
| `m3d_get_last_error` | Returns the last detailed error message. The returned pointer is owned by M3D. |
| `m3d_set_last_error` | Sets the current error message. |
| `m3d_clear_error` | Clears the current error message. |

## Vector, matrix and camera functions

| Function | What it does |
|---|---|
| `m3d_vec3` | Creates a 3D vector. |
| `m3d_vec3_add` | Adds two vectors. |
| `m3d_vec3_sub` | Subtracts one vector from another. |
| `m3d_vec3_scale` | Multiplies a vector by a scalar. |
| `m3d_vec3_dot` | Returns the dot product. |
| `m3d_vec3_cross` | Returns the cross product. |
| `m3d_vec3_length` | Returns vector length. |
| `m3d_vec3_normalize` | Normalizes a vector and writes the result to the output pointer. |
| `m3d_mat4_identity` | Returns an identity matrix. |
| `m3d_mat4_multiply` | Multiplies two matrices. |
| `m3d_mat4_perspective` | Builds a perspective projection matrix. |
| `m3d_mat4_look_at` | Builds a view matrix from eye, target and up vectors. |
| `m3d_transform_identity` | Resets a transform to zero position, zero rotation and unit scale. |
| `m3d_transform_matrix` | Builds a model matrix from an `M3D_Transform`. |
| `m3d_camera_init` | Initializes a camera with a default perspective and aspect ratio. |
| `m3d_camera_look_at` | Updates camera position, target, up and view matrix. |
| `m3d_camera_set_perspective` | Updates the camera projection values and matrix. |
| `m3d_camera_view_projection` | Returns projection multiplied by view. |

## Mesh functions

| Function | What it does |
|---|---|
| `m3d_mesh_create` | Creates a mesh from vertices and triangle indices. |
| `m3d_mesh_from_vertices` | Creates a triangle mesh from an array of positions. |
| `m3d_mesh_create_cube` | Creates a cube with the requested edge length. |
| `m3d_mesh_create_plane` | Creates a subdivided plane. |
| `m3d_mesh_create_sphere` | Creates a UV sphere with configurable rings and segments. |
| `m3d_mesh_create_cylinder` | Creates a cylinder with configurable segment count. |
| `m3d_mesh_create_cone` | Creates a cone with configurable segment count. |
| `m3d_mesh_create_torus` | Creates a torus with major and minor radii and segment counts. |
| `m3d_mesh_load_obj` | Loads the supported OBJ subset described in [formats](formats.md). |
| `m3d_mesh_clone` | Creates an owned copy of a mesh. |
| `m3d_mesh_merge` | Creates a new mesh containing the data from two meshes. |
| `m3d_mesh_destroy` | Releases a mesh. |
| `m3d_mesh_get_info` | Reads mesh counts, bounds and normal availability. |
| `m3d_mesh_get_data` | Returns borrowed pointers to the mesh vertex and index arrays. |
| `m3d_mesh_calculate_normals` | Recalculates vertex normals. |
| `m3d_mesh_calculate_bounds` | Recalculates the mesh AABB. |
| `m3d_mesh_validate` | Checks mesh data and indices. |

`m3d_mesh_create` expects triangle indices. The index count must be divisible by three. Each index must be below `vertex_count`.

## Material functions

| Function | What it does |
|---|---|
| `m3d_material_init` | Sets a material to the default values. |
| `m3d_material_set_roughness` | Sets roughness in the range 0 to 1. |
| `m3d_material_set_metallic` | Sets metallic in the range 0 to 1. |
| `m3d_material_set_opacity` | Sets opacity in the range 0 to 1. |
| `m3d_material_set_emission` | Sets emission strength and RGB color. |
| `m3d_material_set_clearcoat` | Sets the CPU clearcoat amount. |
| `m3d_material_set_sheen` | Sets the CPU sheen amount. |

Material maps are assigned through `diffuse_map`, `normal_map` and `orm_map`. The material does not own those textures. Keep them alive while the material is in use.

## Scene functions

| Function | What it does |
|---|---|
| `m3d_scene_create` | Creates an empty scene. |
| `m3d_scene_destroy` | Releases a scene. It does not destroy its meshes or textures. |
| `m3d_scene_add` | Adds a named mesh with a transform and material and returns an object ID. |
| `m3d_scene_remove` | Removes an object by ID. |
| `m3d_scene_set_transform` | Replaces an object's transform. |
| `m3d_scene_set_material` | Replaces an object's material. |
| `m3d_scene_set_visibility` | Shows or hides an object. |
| `m3d_scene_count` | Returns the number of scene entries. |
| `m3d_scene_get_object` | Reads an entry by index. Returned pointers are borrowed. |

## Spatial queries

| Function | What it does |
|---|---|
| `m3d_aabb_intersects` | Tests two axis-aligned bounds for overlap. |
| `m3d_ray_intersects_aabb` | Tests a ray against an AABB and optionally returns distance. |
| `m3d_ray_cast_mesh` | Tests a ray against a mesh and returns the closest hit when one exists. |

The ray direction should be normalized when the returned distance is expected to be in world units.

## CPU renderer functions

| Function | What it does |
|---|---|
| `m3d_renderer_create` | Creates a CPU renderer and framebuffer. |
| `m3d_renderer_destroy` | Releases the renderer and framebuffer memory. |
| `m3d_renderer_resize` | Reallocates the framebuffer at a new size. Cannot be called during an active frame. |
| `m3d_renderer_begin_frame` | Clears color and depth and starts a frame. |
| `m3d_renderer_end_frame` | Ends the current frame and increments the frame counter. |
| `m3d_renderer_set_viewport` | Sets the viewport rectangle inside the framebuffer. |
| `m3d_renderer_set_culling` | Enables or disables backface culling. |
| `m3d_renderer_set_depth_test` | Enables or disables depth testing. |
| `m3d_renderer_set_blending` | Enables or disables alpha blending. |
| `m3d_renderer_set_wireframe` | Enables or disables depth-tested wireframe rendering. |
| `m3d_renderer_set_shading_mode` | Selects unlit, Lambert or PBR shading. |
| `m3d_renderer_set_texture_filter` | Selects nearest, linear, trilinear or 4x anisotropic filtering. |
| `m3d_renderer_set_ambient_light` | Sets the ambient approximation intensity. |
| `m3d_renderer_set_directional_light` | Sets the direction and intensity of the directional light. |
| `m3d_renderer_set_point_light` | Replaces one of the eight point-light slots. |
| `m3d_renderer_clear_point_lights` | Clears all point-light slots. |
| `m3d_renderer_shadow_begin` | Starts a CPU shadow pass with a light view-projection matrix and map size. |
| `m3d_renderer_shadow_draw_mesh` | Adds a mesh and transform to the active shadow pass. |
| `m3d_renderer_shadow_end` | Completes the shadow pass and enables the resulting map. |
| `m3d_renderer_shadow_disable` | Disables the current shadow map. |
| `m3d_renderer_draw_mesh` | Draws one mesh with a transform, camera and material. |
| `m3d_renderer_draw_scene` | Draws all visible entries in a scene. |
| `m3d_renderer_draw_line_2d` | Draws a 2D line over the framebuffer. |
| `m3d_renderer_draw_rect_2d` | Draws a 2D rectangle, filled or outlined. |
| `m3d_renderer_draw_circle_2d` | Draws a 2D circle, filled or outlined. |
| `m3d_renderer_draw_text` | Draws text with the built-in bitmap font. |
| `m3d_renderer_get_pixels` | Returns the borrowed ARGB framebuffer pointer and dimensions. |
| `m3d_renderer_get_stats` | Reads per-frame renderer counters. |
| `m3d_renderer_save_bmp` | Writes the framebuffer as BMP. |
| `m3d_renderer_save_ppm` | Writes the framebuffer as binary PPM P6. |

Call `m3d_renderer_begin_frame` before drawing and `m3d_renderer_end_frame` when the frame is done. Shadow rendering happens outside the regular frame.

## Texture functions

| Function | What it does |
|---|---|
| `m3d_texture_create` | Creates a texture from ARGB color pixels. |
| `m3d_texture_create_linear` | Creates a texture from ARGB pixels treated as linear data. |
| `m3d_texture_load` | Loads supported BMP or binary PPM image data. |
| `m3d_texture_destroy` | Releases a texture. |
| `m3d_texture_width` | Returns texture width. |
| `m3d_texture_height` | Returns texture height. |
| `m3d_texture_mip_levels` | Returns generated mip level count. |
| `m3d_texture_memory_bytes` | Returns texture allocation size in bytes. |

## OpenGL renderer functions

| Function | What it does |
|---|---|
| `m3d_gpu_material_init` | Initializes a GPU material with white base color, roughness 0.7, full opacity and no optional lobes or maps. |
| `m3d_gpu_renderer_create` | Loads GL functions from the host resolver, compiles shaders and creates the GPU renderer. |
| `m3d_gpu_renderer_destroy` | Releases the GPU renderer and shader program. |
| `m3d_gpu_renderer_begin_frame` | Applies renderer state and clears the host framebuffer. |
| `m3d_gpu_renderer_end_frame` | Ends M3D's frame submission. It does not swap buffers. |
| `m3d_gpu_renderer_set_viewport` | Sets the GL viewport. |
| `m3d_gpu_renderer_set_wireframe` | Enables or disables polygon wireframe mode. |
| `m3d_gpu_renderer_set_ambient` | Sets the ambient approximation intensity. |
| `m3d_gpu_renderer_set_directional_light` | Sets directional light direction, color and intensity. |
| `m3d_gpu_renderer_set_point_light` | Replaces one of eight point-light slots. |
| `m3d_gpu_renderer_clear_point_lights` | Clears all point-light slots. |
| `m3d_gpu_mesh_create` | Uploads an M3D mesh to GPU buffers. |
| `m3d_gpu_mesh_destroy` | Deletes a GPU mesh. |
| `m3d_gpu_texture_create` | Uploads an ARGB texture. Set `linear_data` for normal or ORM data. |
| `m3d_gpu_texture_destroy` | Deletes a GPU texture. |
| `m3d_gpu_renderer_draw_mesh` | Draws an uploaded mesh with a transform, camera and GPU material. |

All GPU resources belong to the renderer and OpenGL context that created them. Keep that context current for every resource operation. The host handles window creation, events and buffer swapping.

## C++ wrappers

`include/m3d.hpp` provides move-only wrappers:

- `m3d::Mesh`
- `m3d::Texture`
- `m3d::Renderer`
- `m3d::Scene`

Each wrapper owns one C handle. Copying is disabled. Moving transfers the handle. `get()` returns the underlying C pointer, `release()` gives up ownership and `reset()` destroys the old handle before taking another one.

There are no C++ wrappers for GPU resources in this release. Use the GPU C API directly.
