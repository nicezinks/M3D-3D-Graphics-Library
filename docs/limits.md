# Limits and current gaps

These are implementation limits for this release. They are not promises that every input below the limit will fit in available system memory.

## Fixed limits

| Item | Limit |
|---|---:|
| CPU framebuffer width or height | 16384 pixels |
| CPU framebuffer pixel count | 16777216 pixels |
| OpenGL renderer width or height | 32768 pixels |
| Texture width or height | 16384 pixels |
| Texture pixel count | 16777216 pixels |
| Texture mip levels | 15 |
| Point light slots | 8 |
| CPU shadow map size | 32 to 2048 per side |
| OBJ file size | 128 MB |
| OBJ line length | 16 KB |
| OBJ parsed item count | 4000000 |
| Image decoded pixel data | 256 MB |
| Mesh and generated primitive item count | 16000000 |
| Scene object count | 1000000 |
| Material roughness | 0 to 1 |
| Material metallic | 0 to 1 |
| Material opacity | 0 to 1 |
| Material clearcoat | 0 to 1 |
| Material sheen | 0 to 1 |
| CPU ambient intensity | 0 to 4 |
| CPU directional intensity | 0 to 8 |
| OpenGL ambient intensity | 0 to 4 |
| OpenGL directional intensity | 0 to 100 |
| Point light range | greater than 0 and at most 1000000 |
| Point light intensity | 0 to 100000 |

## Not in this release

- Native window creation or input handling
- Audio playback or audio mixing
- Physics or collision simulation
- Skeletal animation or animation clips
- glTF, GLB, FBX, STL or PLY import
- OBJ MTL material loading
- PNG, JPEG, HDR, DDS or KTX image loading
- Image-based lighting or a BRDF lookup texture
- Cascaded or point-light shadow maps
- GPU shadow mapping
- GPU text and 2D overlay rendering
- Built-in job system, asset database or plugin loader

The OpenGL renderer requires an OpenGL 3.3 core context supplied by the host application. The 32768 pixel limit is an M3D input cap, not a guarantee from the driver. The actual viewport limit depends on the current GL implementation. The host owns the window, event loop and buffer presentation.

The CPU and GPU PBR paths use direct lighting and an ambient approximation. They do not use environment maps or a BRDF integration LUT. The GPU clearcoat and sheen terms are direct-light layers only. The CPU renderer has the directional shadow map; the GPU renderer does not.
