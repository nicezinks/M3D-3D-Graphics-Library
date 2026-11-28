# API reference

The public C API is declared in `include/m3d.h`, the optional C++ wrappers are in `include/m3d.hpp`

This page groups the functions by job, use the header for the exact parameter types and declarations

## Basic rules

- Functions that return `M3D_Status` report whether the call worked
- Functions that create a handle write it through an `out_*` pointer
- Destroy each handle with its matching `m3d_*_destroy` function
- Do not free library-owned pointers yourself
- Most output pointers must be non-null
- Check the status before using an output value

The main status values are

| Value | Meaning |
|---|---|
| `M3D_OK` | Success |
| `M3D_ERROR_INVALID_ARGUMENT` | Invalid argument |
| `M3D_ERROR_OUT_OF_MEMORY` | Allocation failed |
| `M3D_ERROR_INVALID_STATE` | Wrong object state |
| `M3D_ERROR_OUT_OF_RANGE` | Value outside a supported range |
| `M3D_ERROR_IO` | File or I/O error |
| `M3D_ERROR_CORRUPT_DATA` | Invalid input data |
| `M3D_ERROR_UNSUPPORTED` | Unsupported format or operation |

`m3d_get_last_error()` returns the thread-local detail for the last reported error, do not use it instead of checking the returned status

## Version and errors

| Function | Use |
|---|---|
| `m3d_version_string()` | Get the library version as text |
| `m3d_status_string(status)` | Get a readable status name |
| `m3d_get_last_error()` | Get the detailed thread-local error text |
| `m3d_set_last_error(message)` | Set the current thread's error text |
| `m3d_clear_error()` | Clear the current thread's error text |

The public version macros are `M3D_VERSION_MAJOR`, `M3D_VERSION_MINOR` and `M3D_VERSION_PATCH`

## Public data structures

These are the fields exposed by the public header, the header is still the final reference for exact C types

| Type | Fields |
|---|---|
| `M3D_Vec2` | `x`, `y` |
| `M3D_Vec3` | `x`, `y`, `z` |
| `M3D_Vec4` | `x`, `y`, `z`, `w` |
| `M3D_Mat4` | `m[16]`, the 4x4 matrix values |
| `M3D_Transform` | `position`, `rotation`, `scale` |
| `M3D_Ray` | `origin`, `direction` |
| `M3D_AABB` | `min`, `max` |
| `M3D_Camera` | `position`, `target`, `up`, `fov_y_radians`, `aspect`, `near_plane`, `far_plane`, `view`, `projection` |
| `M3D_Vertex` | `position`, `normal`, `uv`, `color` |
| `M3D_RayHit` | `distance`, `triangle_index`, `position`, `barycentric`, `normal` |
| `M3D_MeshInfo` | `vertex_count`, `index_count`, `triangle_count`, `bounds`, `has_normals` |
| `M3D_Material` | `base_color`, `roughness`, `metallic`, `opacity`, `emissive`, `emissive_color`, `diffuse_map`, `normal_map`, `orm_map`, `clearcoat`, `sheen` |
| `M3D_SceneObjectInfo` | `id`, `name`, `mesh`, `transform`, `material`, `visible` |
| `M3D_PointLight` | `position`, `color`, `intensity`, `range` |
| `M3D_RendererDesc` | `width`, `height`, `clear_color`, `depth_test`, `backface_culling`, `blending`, `wireframe` |
| `M3D_RendererStats` | `frame_index`, `draw_calls`, `triangles_submitted`, `triangles_drawn`, `triangles_culled`, `pixels_written` |
| `M3D_GpuRendererDesc` | `width`, `height`, `clear_color`, `depth_test`, `backface_culling`, `blending`, `get_proc_address` |
| `M3D_GpuMaterial` | `base_color`, `roughness`, `metallic`, `opacity`, `emissive`, `emissive_color`, `albedo_map`, `normal_map`, `orm_map`, `clearcoat`, `sheen` |

`M3D_Material` stores pointers to CPU textures, `M3D_GpuMaterial` stores pointers to GPU textures, keep those types separate

`M3D_PointLight` uses a world-space position, RGB color, intensity and range

`M3D_RendererStats` contains counters for the CPU renderer, it is not a GPU timing query

`M3D_GpuRendererDesc.get_proc_address` must return the OpenGL function pointer for the requested name, the context must already be current

`M3D_Color_ARGB` is not a type, use `M3D_COLOR_ARGB(a, r, g, b)` or `M3D_COLOR_RGB(r, g, b)` to pack colors into `uint32_t` values

## Math and camera

### Vectors

| Function | Use |
|---|---|
| `m3d_vec3(x, y, z)` | Build a 3D vector |
| `m3d_vec3_add(a, b)` | Add two vectors |
| `m3d_vec3_sub(a, b)` | Subtract vectors |
| `m3d_vec3_scale(v, scalar)` | Scale a vector |
| `m3d_vec3_dot(a, b)` | Dot product |
| `m3d_vec3_cross(a, b)` | Cross product |
| `m3d_vec3_length(v)` | Vector length |
| `m3d_vec3_normalize(v, out)` | Normalize a vector, can fail for a zero-length vector |

### Matrices and transforms

| Function | Use |
|---|---|
| `m3d_mat4_identity()` | Identity matrix |
| `m3d_mat4_multiply(a, b)` | Multiply two 4x4 matrices |
| `m3d_mat4_perspective(...)` | Build a perspective projection matrix |
| `m3d_mat4_look_at(...)` | Build a view matrix |
| `m3d_transform_identity(transform)` | Set position and rotation to zero, scale to one |
| `m3d_transform_matrix(transform)` | Convert a transform to a 4x4 matrix |

Angles passed to camera and matrix perspective functions are in radians

### Camera

| Function | Use |
|---|---|
| `m3d_camera_init(camera, aspect)` | Initialize a camera |
| `m3d_camera_look_at(camera, eye, target, up)` | Set camera position and orientation |
| `m3d_camera_set_perspective(...)` | Set FOV, aspect ratio and near/far planes |
| `m3d_camera_view_projection(camera)` | Get projection multiplied by view |

`M3D_Camera` stores position, target, up direction, FOV, aspect ratio, clipping planes, view matrix and projection matrix

## Meshes

### Creation

| Function | Use |
|---|---|
| `m3d_mesh_create(vertices, vertex_count, indices, index_count, out)` | Create an indexed mesh from vertex and index arrays |
| `m3d_mesh_from_vertices(positions, count, out)` | Create a mesh from positions |
| `m3d_mesh_create_cube(edge_length, out)` | Create a cube |
| `m3d_mesh_create_plane(width, depth, segments_x, segments_z, out)` | Create a subdivided plane |
| `m3d_mesh_create_sphere(radius, rings, segments, out)` | Create a sphere |
| `m3d_mesh_create_cylinder(radius, height, segments, out)` | Create a cylinder |
| `m3d_mesh_create_cone(radius, height, segments, out)` | Create a cone |
| `m3d_mesh_create_torus(major_radius, minor_radius, major_segments, minor_segments, out)` | Create a torus |
| `m3d_mesh_load_obj(path, out)` | Load the supported OBJ subset |

### Editing and information

| Function | Use |
|---|---|
| `m3d_mesh_clone(mesh, out)` | Make a copy of a mesh |
| `m3d_mesh_merge(a, b, out)` | Combine two meshes into a new mesh |
| `m3d_mesh_get_info(mesh, out_info)` | Read counts, bounds and normal availability |
| `m3d_mesh_get_data(mesh, out_vertices, out_indices)` | Get read-only pointers to mesh arrays |
| `m3d_mesh_calculate_normals(mesh)` | Recalculate vertex normals |
| `m3d_mesh_calculate_bounds(mesh)` | Recalculate the mesh bounds |
| `m3d_mesh_validate(mesh)` | Check the mesh data |
| `m3d_mesh_destroy(mesh)` | Release a mesh |

`M3D_Vertex` contains position, normal, UV and color, mesh indices describe triangles

## Materials and textures

### CPU material

`M3D_Material` stores base color, roughness, metallic, opacity, emission, emissive color, diffuse map, normal map, ORM map, clearcoat and sheen

| Function | Use |
|---|---|
| `m3d_material_init(material)` | Set default material values |
| `m3d_material_set_roughness(material, value)` | Set roughness |
| `m3d_material_set_metallic(material, value)` | Set metallic |
| `m3d_material_set_opacity(material, value)` | Set opacity |
| `m3d_material_set_emission(material, strength, color)` | Set emission |
| `m3d_material_set_clearcoat(material, value)` | Set clearcoat |
| `m3d_material_set_sheen(material, value)` | Set sheen |

### Textures

| Function | Use |
|---|---|
| `m3d_texture_create(width, height, pixels, out)` | Create a color texture from ARGB pixels |
| `m3d_texture_create_linear(width, height, pixels, out)` | Create a linear-data texture |
| `m3d_texture_load(path, out)` | Load BMP or binary PPM P6 |
| `m3d_texture_width(texture)` | Get texture width |
| `m3d_texture_height(texture)` | Get texture height |
| `m3d_texture_mip_levels(texture)` | Get mip level count |
| `m3d_texture_memory_bytes(texture)` | Get allocated texture memory size |
| `m3d_texture_destroy(texture)` | Release a texture |

Texture creation copies the input pixels, the material only borrows the texture pointer, so keep the texture alive while the material or scene uses it

## Scenes

A scene stores object IDs, names, transforms, visibility and material values, it borrows mesh and texture pointers

| Function | Use |
|---|---|
| `m3d_scene_create(out)` | Create a scene |
| `m3d_scene_destroy(scene)` | Release a scene |
| `m3d_scene_add(scene, name, mesh, transform, material, out_id)` | Add an object |
| `m3d_scene_remove(scene, id)` | Remove an object |
| `m3d_scene_set_transform(scene, id, transform)` | Change an object's transform |
| `m3d_scene_set_material(scene, id, material)` | Change an object's material |
| `m3d_scene_set_visibility(scene, id, visible)` | Show or hide an object |
| `m3d_scene_count(scene)` | Get the number of objects |
| `m3d_scene_get_object(scene, index, out_info)` | Read object information by array index |

Object IDs are not array indices, use the returned ID with the set and remove functions

## Spatial queries

| Function | Use |
|---|---|
| `m3d_aabb_intersects(a, b)` | Test whether two AABBs overlap |
| `m3d_ray_intersects_aabb(ray, box, out_distance)` | Test a ray against an AABB |
| `m3d_ray_cast_mesh(ray, mesh, out_hit, out_has_hit)` | Cast a ray against mesh triangles |

A valid mesh ray cast can return `M3D_OK` with `out_has_hit == 0`, that means the query worked but found no triangle

## CPU renderer

### Renderer setup and state

| Function | Use |
|---|---|
| `m3d_renderer_create(desc, out)` | Create a CPU renderer |
| `m3d_renderer_destroy(renderer)` | Release it |
| `m3d_renderer_resize(renderer, width, height)` | Resize the framebuffer |
| `m3d_renderer_begin_frame(renderer, clear_color)` | Start a frame and clear it |
| `m3d_renderer_end_frame(renderer)` | Finish the frame |
| `m3d_renderer_set_viewport(...)` | Set the drawing viewport |
| `m3d_renderer_set_culling(renderer, enabled)` | Enable or disable backface culling |
| `m3d_renderer_set_depth_test(renderer, enabled)` | Enable or disable depth testing |
| `m3d_renderer_set_blending(renderer, enabled)` | Enable or disable blending |
| `m3d_renderer_set_wireframe(renderer, enabled)` | Enable or disable wireframe |
| `m3d_renderer_set_shading_mode(renderer, mode)` | Select unlit, Lambert or PBR |
| `m3d_renderer_set_texture_filter(renderer, filter)` | Select texture filtering |
| `m3d_renderer_set_ambient_light(renderer, intensity)` | Set ambient approximation |
| `m3d_renderer_set_directional_light(renderer, direction, intensity)` | Set the directional light |
| `m3d_renderer_set_point_light(renderer, slot, light)` | Set one point-light slot |
| `m3d_renderer_clear_point_lights(renderer)` | Clear all point lights |

The point-light slot must be between `0` and `M3D_MAX_POINT_LIGHTS - 1`

### Shadows and drawing

| Function | Use |
|---|---|
| `m3d_renderer_shadow_begin(renderer, light_vp, map_size)` | Start the directional shadow pass |
| `m3d_renderer_shadow_draw_mesh(renderer, mesh, transform)` | Add a mesh to the shadow map |
| `m3d_renderer_shadow_end(renderer)` | Finish the shadow pass |
| `m3d_renderer_shadow_disable(renderer)` | Disable the current shadow map |
| `m3d_renderer_draw_mesh(renderer, mesh, transform, camera, material)` | Draw one mesh |
| `m3d_renderer_draw_scene(renderer, scene, camera)` | Draw visible objects from a scene |

### 2D drawing and output

| Function | Use |
|---|---|
| `m3d_renderer_draw_line_2d(...)` | Draw a line |
| `m3d_renderer_draw_rect_2d(...)` | Draw a rectangle, filled or outline |
| `m3d_renderer_draw_circle_2d(...)` | Draw a circle, filled or outline |
| `m3d_renderer_draw_text(...)` | Draw simple bitmap text |
| `m3d_renderer_get_pixels(...)` | Get the framebuffer pixel pointer and size |
| `m3d_renderer_get_stats(renderer, out_stats)` | Read frame counters |
| `m3d_renderer_save_bmp(renderer, path)` | Save a BMP |
| `m3d_renderer_save_ppm(renderer, path)` | Save a PPM |

The framebuffer pixel order is packed `0xAARRGGBB`, its pointer belongs to the renderer and is overwritten by later frames

## OpenGL renderer

The GPU renderer needs a host-created OpenGL 3.3 core context and a function resolver

### GPU material and renderer

| Function | Use |
|---|---|
| `m3d_gpu_material_init(material)` | Set GPU material defaults |
| `m3d_gpu_renderer_create(desc, out)` | Create the OpenGL renderer and compile its shaders |
| `m3d_gpu_renderer_destroy(renderer)` | Release the renderer |
| `m3d_gpu_renderer_begin_frame(renderer)` | Start a GPU frame and save the GL state M3D changes |
| `m3d_gpu_renderer_end_frame(renderer)` | Finish the frame and restore saved state |
| `m3d_gpu_renderer_set_viewport(...)` | Set the GPU viewport |
| `m3d_gpu_renderer_set_wireframe(renderer, enabled)` | Enable or disable wireframe |
| `m3d_gpu_renderer_set_ambient(renderer, intensity)` | Set ambient approximation |
| `m3d_gpu_renderer_set_directional_light(renderer, direction, color, intensity)` | Set directional light |
| `m3d_gpu_renderer_set_point_light(renderer, slot, light)` | Set a point-light slot |
| `m3d_gpu_renderer_clear_point_lights(renderer)` | Clear all point lights |

### GPU resources and drawing

| Function | Use |
|---|---|
| `m3d_gpu_mesh_create(renderer, mesh, out)` | Upload a CPU mesh to this GPU renderer |
| `m3d_gpu_mesh_destroy(mesh)` | Delete an uploaded mesh |
| `m3d_gpu_texture_create(renderer, width, height, pixels, linear_data, out)` | Upload a texture, choose color or linear data |
| `m3d_gpu_texture_destroy(texture)` | Delete an uploaded texture |
| `m3d_gpu_renderer_draw_mesh(renderer, mesh, transform, camera, material)` | Draw an uploaded mesh |

GPU meshes and textures belong to the renderer and GL context that created them, do not move them to another renderer

## C++ wrappers

`m3d.hpp` contains four move-only wrappers

| Type | Wrapped C handle |
|---|---|
| `m3d::Mesh` | `M3D_Mesh*` |
| `m3d::Texture` | `M3D_Texture*` |
| `m3d::Renderer` | `M3D_Renderer*` |
| `m3d::Scene` | `M3D_Scene*` |

Each wrapper provides `get()`, `release()`, `reset()` and an explicit `operator bool()`

Copying is disabled, moving transfers the handle, destruction calls the matching C destroy function

There are no C++ wrappers for the GPU renderer, GPU mesh or GPU texture in this release

## Main public types and constants

| Type or constant | Purpose |
|---|---|
| `M3D_Vec2`, `M3D_Vec3`, `M3D_Vec4` | Vector values |
| `M3D_Mat4` | 4x4 matrix |
| `M3D_Transform` | Position, rotation and scale |
| `M3D_Camera` | Camera state and matrices |
| `M3D_Vertex` | Position, normal, UV and color |
| `M3D_MeshInfo` | Mesh counts and bounds |
| `M3D_Material` | CPU material |
| `M3D_GpuMaterial` | OpenGL material |
| `M3D_SceneObjectInfo` | Scene object data |
| `M3D_PointLight` | Point-light data |
| `M3D_RendererStats` | CPU renderer counters |
| `M3D_Ray`, `M3D_RayHit`, `M3D_AABB` | Spatial query data |
| `M3D_RendererDesc` | CPU renderer creation settings |
| `M3D_GpuRendererDesc` | GPU renderer settings and GL resolver |
| `M3D_MAX_POINT_LIGHTS` | Maximum point-light slots, 8 |
| `M3D_MAX_NAME` | Scene name buffer limit constant, 64 |
| `M3D_COLOR_ARGB` | Pack an ARGB color |
| `M3D_COLOR_RGB` | Pack an opaque RGB color |
| `M3D_INVALID_OBJECT_ID` | Invalid scene object ID, 0 |

`M3D_ShadingMode` values are `M3D_SHADE_UNLIT`, `M3D_SHADE_LAMBERT` and `M3D_SHADE_PBR`

`M3D_TextureFilter` values are `M3D_FILTER_NEAREST`, `M3D_FILTER_LINEAR`, `M3D_FILTER_TRILINEAR` and `M3D_FILTER_ANISOTROPIC_4X`
