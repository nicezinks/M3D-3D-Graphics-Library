# Meshes and image formats

## Mesh creation

M3D can create a mesh from vertices and indices or generate these primitives directly:

- cube
- plane with configurable subdivisions
- UV sphere
- cylinder
- cone
- torus

A vertex contains position, normal, UV coordinates and RGBA color. `m3d_mesh_create` expects triangle indices. The index count must be divisible by three and every index must refer to an existing vertex.

`m3d_mesh_from_vertices` builds a mesh from positions and calculates the mesh data used by the renderer. Use `m3d_mesh_calculate_normals` when a mesh needs regenerated normals. `m3d_mesh_calculate_bounds` updates its AABB.

`m3d_mesh_clone` copies a mesh. `m3d_mesh_merge` combines two meshes into a new mesh. `m3d_mesh_validate` checks the mesh data before it is used.

## OBJ inputs

`m3d_mesh_load_obj` reads OBJ files with:

- `v` position records
- `vt` texture coordinates
- `vn` normals
- `f` faces with positive or negative indices
- `v`, `v/vt`, `v//vn` and `v/vt/vn` face corner notation

Faces with more than three corners are triangulated as a fan. Vertices are expanded per face corner so separate UV or normal indices remain separate. Missing normals are filled with a face normal.

This is a mesh importer, not a full Wavefront scene importer. It ignores material libraries, groups, object names, smoothing groups and other metadata. It does not load MTL files or image paths from an OBJ file. Load textures separately and assign them to an M3D material.

## Image input

`m3d_texture_load` reads:

- BMP 24-bit or 32-bit RGB with no compression
- binary PPM P6 with max value 255

Other BMP variants and PPM P3 are not supported. PNG, JPEG, TGA, HDR, DDS and KTX are not supported by this loader.

All loaded images are converted to 32-bit ARGB pixels in memory. Texture creation generates a mip chain. Image dimensions are limited to 16384 pixels per side and 16777216 total pixels. The image decoder rejects files whose decoded pixel data would exceed its 256 MB input limit.

## Texture data

`m3d_texture_create` treats input pixels as color data. `m3d_texture_create_linear` marks the input as linear data. Use the linear variant for normal maps, ORM maps and other numeric texture data. Keep textures alive while materials or scenes refer to them.

The CPU material map slots are:

- `diffuse_map`: albedo color
- `normal_map`: tangent-space normal data
- `orm_map`: red occlusion, green roughness and blue metallic

The OBJ loader does not produce tangent vectors as a separate vertex attribute. The CPU renderer derives a tangent basis from world positions and UVs per triangle. Tangent-space normal maps therefore need valid UV coordinates. Triangles with degenerate UV coordinates fall back to their interpolated vertex normals.
