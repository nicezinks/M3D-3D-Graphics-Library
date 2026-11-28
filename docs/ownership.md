# Memory and ownership

M3D uses explicit create and destroy functions in C, if a function gives you a handle, you own it unless the docs say the pointer is borrowed

Always use the matching destroy function, do not pass M3D handles to `free`, `delete` or another allocator

```c
M3D_Mesh *mesh = NULL;

if (m3d_mesh_create_cube(1.0f, &mesh) == M3D_OK) {
    /* use mesh */
    m3d_mesh_destroy(mesh);
}
```

After destroying a handle, do not use it again

## Scenes borrow meshes and textures

A scene does not own the meshes it references, and it copies material values rather than taking ownership of them

Texture pointers inside those copied materials are borrowed too, keep every referenced mesh and texture alive while the scene uses them

A safe cleanup order is

1. Destroy the scene
2. Destroy the textures
3. Destroy the meshes

Removing an object from a scene stops that scene entry from using its mesh and material pointers

Pointers returned through `M3D_SceneObjectInfo`, including the object name and mesh pointer, are borrowed, do not free them

## Data returned by M3D

`m3d_mesh_get_data` gives read-only pointers to arrays owned by the mesh, they stay valid while the mesh exists and its data is not replaced

Mesh creation copies the input vertex and index arrays

`m3d_renderer_get_pixels` returns a pointer to the CPU renderer framebuffer, the pixel format is packed `0xAARRGGBB`

That pointer belongs to the renderer, it stays valid until resize or destroy, and the next frame can overwrite its contents

Texture creation copies the pixel array you pass in, you can release the source array after the call

`m3d_get_last_error` returns M3D's thread-local error buffer, copy the text when you need to keep it longer because a later error on the same thread can replace it

## OpenGL resources

GPU meshes and textures belong to the GPU renderer and the OpenGL context used to create them

Keep that context current while creating, uploading, drawing and destroying GPU resources

Destroy GPU meshes and textures before destroying their GPU renderer, and destroy the renderer before releasing the OpenGL context

Do not use a GPU mesh or texture with another M3D GPU renderer

## OpenGL state

`m3d_gpu_renderer_begin_frame` saves the GL state that M3D changes, then sets the state needed for rendering

While the frame is active, avoid unrelated host GL calls, `m3d_gpu_renderer_end_frame` restores the saved state

Mesh and texture uploads also restore the bindings and pixel-unpack settings they temporarily change

## C++ wrappers

`m3d.hpp` provides move-only wrappers for

- `m3d::Mesh`
- `m3d::Texture`
- `m3d::Renderer`
- `m3d::Scene`

Their destructors call the matching C destroy function, copying is disabled and moving transfers the handle

- `get()` returns the raw pointer without transferring ownership
- `release()` returns the raw pointer and leaves the wrapper empty
- `reset()` destroys the current handle and can store another one
- `operator bool()` checks whether the wrapper has a handle

The wrappers do not change scene ownership, the scene still borrows its meshes and textures, so keep those resources alive longer than the scene

The GPU renderer, GPU mesh and GPU texture do not have C++ wrappers in this release

## Errors

Most operations return `M3D_Status`

| Status | Meaning |
|---|---|
| `M3D_OK` | The call worked |
| `M3D_ERROR_INVALID_ARGUMENT` | A required pointer or value is invalid |
| `M3D_ERROR_OUT_OF_MEMORY` | An allocation failed |
| `M3D_ERROR_INVALID_STATE` | The object is in the wrong state for that call |
| `M3D_ERROR_OUT_OF_RANGE` | A value is outside the allowed range |
| `M3D_ERROR_IO` | A file or other I/O operation failed |
| `M3D_ERROR_CORRUPT_DATA` | The input data is invalid or incomplete |
| `M3D_ERROR_UNSUPPORTED` | The requested format or feature is not supported |

Use `m3d_status_string(status)` for the short status name and `m3d_get_last_error()` for the detailed message

The error buffer is thread-local and has 256 bytes, a later error on the same thread can replace it

Not every successful call clears an older error, always check the status returned by the operation instead of guessing from the last error text

A ray cast can succeed as a query and still miss, `m3d_ray_cast_mesh` returns `M3D_OK` for a valid query, check `out_has_hit` before reading `M3D_RayHit`

## Threads

M3D does not internally synchronize meshes, scenes, textures or CPU renderers

Do not mutate or destroy a handle while another thread is using it unless your app protects that access

Use separate renderer instances per rendering thread or add your own synchronization, OpenGL calls must run on the thread that owns the current context
