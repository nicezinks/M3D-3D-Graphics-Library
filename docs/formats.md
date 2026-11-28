# Mesh and image formats

M3D only loads the formats listed here, a file extension by itself does not mean the file is supported

## OBJ meshes

Load a mesh with

```c
M3D_Mesh *mesh = NULL;
M3D_Status status = m3d_mesh_load_obj("model.obj", &mesh);
```

The OBJ loader reads

- `v`, vertex positions
- `vt`, texture coordinates
- `vn`, vertex normals
- `f`, polygon faces

Face references can use positive or negative indices, and can use position-only, position/UV, position//normal or position/UV/normal corners

Polygons with more than three corners are converted to triangles using a fan, missing UVs become `(0, 0)`, missing normals are generated from the face

The loader does not load materials or textures from MTL files, it does not build a hierarchy or preserve separate OBJ objects and groups

### OBJ limits

- Maximum file size, 128 MiB
- Maximum line size, 16 KiB
- Maximum face size, 4096 corners
- Maximum internal item count, 4,000,000

Invalid indices, zero indices, invalid numeric values and faces with fewer than three corners are rejected

## Images and textures

`m3d_texture_load` accepts these file types

| Format | Supported data |
|---|---|
| BMP | Uncompressed 24-bit or 32-bit RGB |
| PPM | Binary P6, max value 255 |

Compressed BMP, indexed BMP, grayscale PPM, ASCII PPM P3 and other image formats are not supported

For BMP, both top-down and bottom-up images are handled, 32-bit BMP pixels with a zero alpha byte are treated as fully opaque

For PPM, M3D expects binary P6 data with three bytes per pixel

### Image limits

- Maximum width or height, 16,384 pixels
- Maximum total pixel count, 16,777,216
- Maximum decoded image data, 256 MiB

The loader rejects dimensions that exceed these limits, as well as truncated or invalid pixel data

## Creating textures from memory

You can also create a texture from an array of packed `0xAARRGGBB` pixels

```c
M3D_Texture *texture = NULL;

M3D_Status status = m3d_texture_create(
    width,
    height,
    pixels,
    &texture
);
```

The regular function creates a color texture, use `m3d_texture_create_linear` for numeric data such as normal maps and ORM maps

Texture creation copies the input pixels, so the original array can be freed after the call returns

## Saving rendered images

The CPU renderer can save its framebuffer as BMP or PPM

```c
m3d_renderer_save_bmp(renderer, "frame.bmp");
m3d_renderer_save_ppm(renderer, "frame.ppm");
```

These functions save the current CPU framebuffer, they do not export a mesh or scene

## Formats that are not supported

There is no glTF, GLB, FBX, STL, PLY, 3DS or USD loader in this version

There is also no MTL material import, animation import or scene-file loader
