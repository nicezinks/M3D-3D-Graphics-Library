# Memory and ownership

M3D uses explicit create and destroy functions in C. Every handle returned by a create or load function belongs to the caller and must be released with the matching destroy function.

```c
M3D_Mesh *mesh = NULL;
if (m3d_mesh_create_cube(1.0f, &mesh) == M3D_OK) {
    m3d_mesh_destroy(mesh);
}
```

Do not pass M3D handles to `free`, `delete` or another allocator. Do not use a handle after its matching destroy function has been called.

## Scene references

A scene does not own its meshes or textures. It stores mesh pointers and copies material values. Texture pointers inside the copied materials are borrowed too. Keep every referenced mesh and texture alive until the scene entry is removed or the scene is destroyed.

Destroy the scene before destroying the meshes and textures used by its entries. The name returned by `m3d_scene_get_object` is borrowed and can become invalid after a scene mutation or destruction. Mesh and texture pointers in `M3D_SceneObjectInfo` are borrowed too.

## Returned data

`m3d_mesh_get_data` returns read-only pointers to arrays owned by the mesh. The pointers stay valid while the mesh exists and its data is not replaced. Mesh creation copies its input arrays.

`m3d_renderer_get_pixels` returns a row-major framebuffer pointer. Each element is a packed `0xAARRGGBB` pixel. The pointer belongs to the renderer and remains valid until resize or destroy. A later frame overwrites its contents.

Texture creation copies the input pixels. The source pixel array can be released as soon as the call returns. `m3d_get_last_error` returns a pointer to M3D's thread-local error buffer. Copy the text if it must outlive the next error on that thread.

## GPU resources

GPU meshes and textures belong to the renderer and OpenGL context that created them. Keep that context current while creating, drawing and destroying GPU resources. Destroy GPU meshes and textures before destroying the GPU renderer and before releasing the GL context.

A GPU mesh or texture must not be used with another M3D GPU renderer. A GPU resource must not outlive the context that owns it.

The GPU renderer saves the GL state it changes at `m3d_gpu_renderer_begin_frame` and restores it at `m3d_gpu_renderer_end_frame`. M3D owns the relevant GL state during the active frame. Do not mix unrelated host rendering calls into that interval. Mesh and texture upload also restore the bindings and pixel-unpack settings they temporarily use.

## C++ wrappers

`m3d.hpp` contains move-only wrappers for `Mesh`, `Texture`, `Renderer` and `Scene`. Their destructors call the matching C destroy function. Copying is disabled and moving transfers the handle.

`get()` returns the raw handle without transferring ownership. `release()` gives up ownership. `reset()` destroys the current handle and optionally stores another one. `operator bool()` checks whether the wrapper contains a handle.

The wrappers do not change scene ownership. A scene still borrows its meshes and textures. Declare the mesh and texture owners so they outlive the scene.

## Errors

Most functions return `M3D_Status`. `M3D_OK` means the call succeeded. Other values identify invalid arguments, allocation failure, invalid state, range errors, I/O errors, corrupt data or unsupported input.

Use `m3d_status_string(status)` for a readable status name. Use `m3d_get_last_error()` for the detailed message. The error message is thread-local and stored in a 256-byte buffer. A later error on the same thread can replace it. `m3d_get_last_error` returns `no error` when no message is set. Not every successful call clears an older error, so always check the status returned by the operation.

A valid ray cast can miss. `m3d_ray_cast_mesh` returns `M3D_OK` for a valid query even when there is no hit. Check `out_has_hit` before reading `M3D_RayHit`.

## Threads

M3D does not internally synchronize meshes, scenes, textures or CPU renderers. Do not mutate or destroy a handle while another thread is using it unless the application protects that access. Use one renderer per rendering thread or add your own synchronization. OpenGL calls must run on the thread that owns the current context.
