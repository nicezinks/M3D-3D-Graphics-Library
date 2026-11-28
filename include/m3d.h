#ifndef M3D_H
#define M3D_H

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32) || defined(__CYGWIN__)
#if defined(M3D_BUILD)
#define M3D_API __declspec(dllexport)
#else
#define M3D_API __declspec(dllimport)
#endif
#else
#define M3D_API __attribute__((visibility("default")))
#endif


#ifdef __cplusplus
extern "C" {
#endif

#define M3D_VERSION_MAJOR 0
#define M3D_VERSION_MINOR 1
#define M3D_VERSION_PATCH 5
#define M3D_MAX_NAME 64u
#define M3D_COLOR_ARGB(a, r, g, b)                                                                 \
    ((uint32_t)((((uint32_t)(a) & 255u) << 24) | (((uint32_t)(r) & 255u) << 16) |                  \
                (((uint32_t)(g) & 255u) << 8) | ((uint32_t)(b) & 255u)))
#define M3D_COLOR_RGB(r, g, b) M3D_COLOR_ARGB(255u, (r), (g), (b))

typedef enum M3D_Status {
    M3D_OK = 0,
    M3D_ERROR_INVALID_ARGUMENT,
    M3D_ERROR_OUT_OF_MEMORY,
    M3D_ERROR_INVALID_STATE,
    M3D_ERROR_OUT_OF_RANGE,
    M3D_ERROR_IO,
    M3D_ERROR_CORRUPT_DATA,
    M3D_ERROR_UNSUPPORTED
} M3D_Status;

M3D_API const char *m3d_version_string(void);
M3D_API const char *m3d_status_string(M3D_Status status);
M3D_API const char *m3d_get_last_error(void);
M3D_API void m3d_set_last_error(const char *message);
M3D_API void m3d_clear_error(void);

typedef struct M3D_Vec2 {
    float x, y;
} M3D_Vec2;
typedef struct M3D_Vec3 {
    float x, y, z;
} M3D_Vec3;
typedef struct M3D_Vec4 {
    float x, y, z, w;
} M3D_Vec4;
typedef struct M3D_Mat4 {
    float m[16];
} M3D_Mat4;
typedef struct M3D_Transform {
    M3D_Vec3 position;
    M3D_Vec3 rotation;
    M3D_Vec3 scale;
} M3D_Transform;
typedef struct M3D_Ray {
    M3D_Vec3 origin, direction;
} M3D_Ray;
typedef struct M3D_AABB {
    M3D_Vec3 min, max;
} M3D_AABB;

typedef struct M3D_Camera {
    M3D_Vec3 position;
    M3D_Vec3 target;
    M3D_Vec3 up;
    float fov_y_radians;
    float aspect;
    float near_plane;
    float far_plane;
    M3D_Mat4 view;
    M3D_Mat4 projection;
} M3D_Camera;

M3D_API M3D_Vec3 m3d_vec3(float x, float y, float z);
M3D_API M3D_Vec3 m3d_vec3_add(M3D_Vec3 a, M3D_Vec3 b);
M3D_API M3D_Vec3 m3d_vec3_sub(M3D_Vec3 a, M3D_Vec3 b);
M3D_API M3D_Vec3 m3d_vec3_scale(M3D_Vec3 v, float scalar);
M3D_API float m3d_vec3_dot(M3D_Vec3 a, M3D_Vec3 b);
M3D_API M3D_Vec3 m3d_vec3_cross(M3D_Vec3 a, M3D_Vec3 b);
M3D_API float m3d_vec3_length(M3D_Vec3 v);
M3D_API M3D_Status m3d_vec3_normalize(M3D_Vec3 v, M3D_Vec3 *out);
M3D_API M3D_Mat4 m3d_mat4_identity(void);
M3D_API M3D_Mat4 m3d_mat4_multiply(M3D_Mat4 a, M3D_Mat4 b);
M3D_API M3D_Status m3d_mat4_perspective(
    float fov_y_radians, float aspect, float near_plane, float far_plane, M3D_Mat4 *out);
M3D_API M3D_Status m3d_mat4_look_at(M3D_Vec3 eye, M3D_Vec3 target, M3D_Vec3 up, M3D_Mat4 *out);
M3D_API M3D_Mat4 m3d_transform_matrix(const M3D_Transform *transform);
M3D_API void m3d_transform_identity(M3D_Transform *transform);
M3D_API M3D_Status m3d_camera_init(M3D_Camera *camera, float aspect);
M3D_API M3D_Status m3d_camera_look_at(M3D_Camera *camera,
                                           M3D_Vec3 eye,
                                           M3D_Vec3 target,
                                           M3D_Vec3 up);
M3D_API M3D_Status m3d_camera_set_perspective(
    M3D_Camera *camera, float fov_y_radians, float aspect, float near_plane, float far_plane);
M3D_API M3D_Mat4 m3d_camera_view_projection(const M3D_Camera *camera);

typedef struct M3D_Vertex {
    M3D_Vec3 position;
    M3D_Vec3 normal;
    M3D_Vec2 uv;
    M3D_Vec4 color;
} M3D_Vertex;
typedef struct M3D_Mesh M3D_Mesh;
typedef struct M3D_RayHit {
    float distance;
    uint32_t triangle_index;
    M3D_Vec3 position;
    M3D_Vec3 barycentric;
    M3D_Vec3 normal;
} M3D_RayHit;
typedef struct M3D_MeshInfo {
    uint32_t vertex_count;
    uint32_t index_count;
    uint32_t triangle_count;
    M3D_AABB bounds;
    int has_normals;
} M3D_MeshInfo;

M3D_API M3D_Status m3d_mesh_create(const M3D_Vertex *vertices,
                                        uint32_t vertex_count,
                                        const uint32_t *indices,
                                        uint32_t index_count,
                                        M3D_Mesh **out_mesh);
M3D_API M3D_Status m3d_mesh_from_vertices(const M3D_Vec3 *positions,
                                               uint32_t count,
                                               M3D_Mesh **out_mesh);
M3D_API M3D_Status m3d_mesh_create_cube(float edge_length, M3D_Mesh **out_mesh);
M3D_API M3D_Status m3d_mesh_create_plane(
    float width, float depth, uint32_t segments_x, uint32_t segments_z, M3D_Mesh **out_mesh);
M3D_API M3D_Status m3d_mesh_create_sphere(float radius,
                                               uint32_t rings,
                                               uint32_t segments,
                                               M3D_Mesh **out_mesh);
M3D_API M3D_Status m3d_mesh_create_cylinder(float radius,
                                                 float height,
                                                 uint32_t segments,
                                                 M3D_Mesh **out_mesh);
M3D_API M3D_Status m3d_mesh_create_cone(float radius,
                                             float height,
                                             uint32_t segments,
                                             M3D_Mesh **out_mesh);
M3D_API M3D_Status m3d_mesh_create_torus(float major_radius,
                                              float minor_radius,
                                              uint32_t major_segments,
                                              uint32_t minor_segments,
                                              M3D_Mesh **out_mesh);
M3D_API M3D_Status m3d_mesh_load_obj(const char *path, M3D_Mesh **out_mesh);
M3D_API M3D_Status m3d_mesh_clone(const M3D_Mesh *mesh, M3D_Mesh **out_mesh);
M3D_API M3D_Status m3d_mesh_merge(const M3D_Mesh *a, const M3D_Mesh *b, M3D_Mesh **out_mesh);
M3D_API void m3d_mesh_destroy(M3D_Mesh *mesh);
M3D_API M3D_Status m3d_mesh_get_info(const M3D_Mesh *mesh, M3D_MeshInfo *out_info);
M3D_API M3D_Status m3d_mesh_get_data(const M3D_Mesh *mesh,
                                          const M3D_Vertex **out_vertices,
                                          const uint32_t **out_indices);
M3D_API M3D_Status m3d_mesh_calculate_normals(M3D_Mesh *mesh);
M3D_API M3D_Status m3d_mesh_calculate_bounds(M3D_Mesh *mesh);
M3D_API M3D_Status m3d_mesh_validate(const M3D_Mesh *mesh);

typedef struct M3D_Texture M3D_Texture;
typedef struct M3D_Material {
    M3D_Vec4 base_color;
    float roughness;
    float metallic;
    float opacity;
    float emissive;
    M3D_Vec3 emissive_color;
    const M3D_Texture *diffuse_map;
    const M3D_Texture *normal_map;
    const M3D_Texture *orm_map;
    float clearcoat;
    float sheen;
} M3D_Material;
M3D_API void m3d_material_init(M3D_Material *material);
M3D_API M3D_Status m3d_material_set_roughness(M3D_Material *material, float value);
M3D_API M3D_Status m3d_material_set_metallic(M3D_Material *material, float value);
M3D_API M3D_Status m3d_material_set_opacity(M3D_Material *material, float value);
M3D_API M3D_Status m3d_material_set_emission(M3D_Material *material,
                                                  float strength,
                                                  M3D_Vec3 color);
M3D_API M3D_Status m3d_material_set_clearcoat(M3D_Material *material, float value);
M3D_API M3D_Status m3d_material_set_sheen(M3D_Material *material, float value);

typedef struct M3D_Scene M3D_Scene;
typedef uint32_t M3D_ObjectId;
#define M3D_INVALID_OBJECT_ID 0u
typedef struct M3D_SceneObjectInfo {
    M3D_ObjectId id;
    const char *name;
    const M3D_Mesh *mesh;
    M3D_Transform transform;
    M3D_Material material;
    int visible;
} M3D_SceneObjectInfo;
M3D_API M3D_Status m3d_scene_create(M3D_Scene **out_scene);
M3D_API void m3d_scene_destroy(M3D_Scene *scene);
M3D_API M3D_Status m3d_scene_add(M3D_Scene *scene,
                                      const char *name,
                                      const M3D_Mesh *mesh,
                                      const M3D_Transform *transform,
                                      const M3D_Material *material,
                                      M3D_ObjectId *out_id);
M3D_API M3D_Status m3d_scene_remove(M3D_Scene *scene, M3D_ObjectId id);
M3D_API M3D_Status m3d_scene_set_transform(M3D_Scene *scene,
                                                M3D_ObjectId id,
                                                const M3D_Transform *transform);
M3D_API M3D_Status m3d_scene_set_material(M3D_Scene *scene,
                                               M3D_ObjectId id,
                                               const M3D_Material *material);
M3D_API M3D_Status m3d_scene_set_visibility(M3D_Scene *scene, M3D_ObjectId id, int visible);
M3D_API uint32_t m3d_scene_count(const M3D_Scene *scene);
M3D_API M3D_Status m3d_scene_get_object(const M3D_Scene *scene,
                                             uint32_t index,
                                             M3D_SceneObjectInfo *out_info);

M3D_API int m3d_aabb_intersects(M3D_AABB a, M3D_AABB b);

M3D_API int m3d_ray_intersects_aabb(M3D_Ray ray, M3D_AABB box, float *out_distance);
M3D_API M3D_Status m3d_ray_cast_mesh(M3D_Ray ray,
                                          const M3D_Mesh *mesh,
                                          M3D_RayHit *out_hit,
                                          int *out_has_hit);

typedef struct M3D_Renderer M3D_Renderer;
typedef struct M3D_PointLight {
    M3D_Vec3 position;
    M3D_Vec3 color;
    float intensity;
    float range;
} M3D_PointLight;
#define M3D_MAX_POINT_LIGHTS 8u
typedef enum M3D_TextureFilter {
    M3D_FILTER_NEAREST = 0,
    M3D_FILTER_LINEAR = 1,
    M3D_FILTER_TRILINEAR = 2,
    M3D_FILTER_ANISOTROPIC_4X = 3
} M3D_TextureFilter;
typedef enum M3D_ShadingMode {
    M3D_SHADE_UNLIT = 0,
    M3D_SHADE_LAMBERT = 1,
    M3D_SHADE_PBR = 2
} M3D_ShadingMode;
typedef struct M3D_RendererDesc {
    uint32_t width, height;
    uint32_t clear_color;
    int depth_test;
    int backface_culling;
    int blending;
    int wireframe;
} M3D_RendererDesc;
typedef struct M3D_RendererStats {
    uint64_t frame_index;
    uint64_t draw_calls;
    uint64_t triangles_submitted;
    uint64_t triangles_drawn;
    uint64_t triangles_culled;
    uint64_t pixels_written;
} M3D_RendererStats;

M3D_API M3D_Status m3d_renderer_create(const M3D_RendererDesc *desc,
                                                M3D_Renderer **out_renderer);
M3D_API void m3d_renderer_destroy(M3D_Renderer *renderer);
M3D_API M3D_Status m3d_renderer_resize(M3D_Renderer *renderer,
                                                uint32_t width,
                                                uint32_t height);
M3D_API M3D_Status m3d_renderer_begin_frame(M3D_Renderer *renderer, uint32_t clear_color);
M3D_API M3D_Status m3d_renderer_end_frame(M3D_Renderer *renderer);
M3D_API M3D_Status m3d_renderer_set_viewport(
    M3D_Renderer *renderer, int32_t x, int32_t y, uint32_t width, uint32_t height);
M3D_API M3D_Status m3d_renderer_set_culling(M3D_Renderer *renderer, int enabled);
M3D_API M3D_Status m3d_renderer_set_depth_test(M3D_Renderer *renderer, int enabled);
M3D_API M3D_Status m3d_renderer_set_blending(M3D_Renderer *renderer, int enabled);
M3D_API M3D_Status m3d_renderer_set_wireframe(M3D_Renderer *renderer, int enabled);
M3D_API M3D_Status m3d_renderer_set_shading_mode(M3D_Renderer *renderer,
                                                          M3D_ShadingMode mode);
M3D_API M3D_Status m3d_renderer_set_texture_filter(M3D_Renderer *renderer,
                                                            M3D_TextureFilter filter);
M3D_API M3D_Status m3d_renderer_set_ambient_light(M3D_Renderer *renderer, float intensity);
M3D_API M3D_Status m3d_renderer_set_directional_light(M3D_Renderer *renderer,
                                                               M3D_Vec3 direction,
                                                               float intensity);
M3D_API M3D_Status m3d_renderer_set_point_light(M3D_Renderer *renderer,
                                                      uint32_t slot,
                                                      const M3D_PointLight *light);
M3D_API M3D_Status m3d_renderer_clear_point_lights(M3D_Renderer *renderer);

M3D_API M3D_Status m3d_renderer_shadow_begin(M3D_Renderer *renderer,
                                                      M3D_Mat4 light_view_projection,
                                                      uint32_t map_size);
M3D_API M3D_Status m3d_renderer_shadow_draw_mesh(M3D_Renderer *renderer,
                                                          const M3D_Mesh *mesh,
                                                          const M3D_Transform *transform);
M3D_API M3D_Status m3d_renderer_shadow_end(M3D_Renderer *renderer);
M3D_API void m3d_renderer_shadow_disable(M3D_Renderer *renderer);
M3D_API M3D_Status m3d_renderer_draw_mesh(M3D_Renderer *renderer,
                                                   const M3D_Mesh *mesh,
                                                   const M3D_Transform *transform,
                                                   const M3D_Camera *camera,
                                                   const M3D_Material *material);
M3D_API M3D_Status m3d_renderer_draw_scene(M3D_Renderer *renderer,
                                                    const M3D_Scene *scene,
                                                    const M3D_Camera *camera);
M3D_API M3D_Status
m3d_renderer_draw_line_2d(M3D_Renderer *renderer, int x0, int y0, int x1, int y1, uint32_t color);
M3D_API M3D_Status m3d_renderer_draw_rect_2d(M3D_Renderer *renderer,
                                                  int x,
                                                  int y,
                                                  uint32_t width,
                                                  uint32_t height,
                                                  uint32_t color,
                                                  int filled);
M3D_API M3D_Status m3d_renderer_draw_circle_2d(M3D_Renderer *renderer,
                                                    int center_x,
                                                    int center_y,
                                                    uint32_t radius,
                                                    uint32_t color,
                                                    int filled);
M3D_API M3D_Status m3d_renderer_draw_text(M3D_Renderer *renderer,
                                                int x,
                                                int y,
                                                const char *text,
                                                uint32_t color,
                                                uint32_t scale);
M3D_API M3D_Status m3d_renderer_get_pixels(const M3D_Renderer *renderer,
                                                    const uint32_t **out_pixels,
                                                    uint32_t *out_width,
                                                    uint32_t *out_height);
M3D_API M3D_Status m3d_renderer_get_stats(const M3D_Renderer *renderer,
                                                   M3D_RendererStats *out_stats);
M3D_API M3D_Status m3d_renderer_save_bmp(const M3D_Renderer *renderer, const char *path);
M3D_API M3D_Status m3d_renderer_save_ppm(const M3D_Renderer *renderer, const char *path);

M3D_API M3D_Status m3d_texture_create(uint32_t width,
                                               uint32_t height,
                                               const uint32_t *argb_pixels,
                                               M3D_Texture **out_texture);
M3D_API M3D_Status m3d_texture_create_linear(uint32_t width,
                                                      uint32_t height,
                                                      const uint32_t *argb_pixels,
                                                      M3D_Texture **out_texture);
M3D_API M3D_Status m3d_texture_load(const char *path, M3D_Texture **out_texture);
M3D_API void m3d_texture_destroy(M3D_Texture *texture);
M3D_API uint32_t m3d_texture_width(const M3D_Texture *texture);
M3D_API uint32_t m3d_texture_height(const M3D_Texture *texture);
M3D_API uint32_t m3d_texture_mip_levels(const M3D_Texture *texture);
M3D_API size_t m3d_texture_memory_bytes(const M3D_Texture *texture);

typedef void (*M3D_GLProc)(void);
typedef M3D_GLProc (*M3D_GLProcResolver)(const char *name);
typedef struct M3D_GpuRenderer M3D_GpuRenderer;
typedef struct M3D_GpuMesh M3D_GpuMesh;
typedef struct M3D_GpuTexture M3D_GpuTexture;
typedef struct M3D_GpuRendererDesc {
    uint32_t width;
    uint32_t height;
    uint32_t clear_color;
    int depth_test;
    int backface_culling;
    int blending;
    M3D_GLProcResolver get_proc_address;
} M3D_GpuRendererDesc;
typedef struct M3D_GpuMaterial {
    M3D_Vec4 base_color;
    float roughness;
    float metallic;
    float opacity;
    float emissive;
    M3D_Vec3 emissive_color;
    const M3D_GpuTexture *albedo_map;
    const M3D_GpuTexture *normal_map;
    const M3D_GpuTexture *orm_map;
    float clearcoat;
    float sheen;
} M3D_GpuMaterial;

M3D_API void m3d_gpu_material_init(M3D_GpuMaterial *material);
M3D_API M3D_Status m3d_gpu_renderer_create(const M3D_GpuRendererDesc *desc,
                                                   M3D_GpuRenderer **out_renderer);
M3D_API void m3d_gpu_renderer_destroy(M3D_GpuRenderer *renderer);
M3D_API M3D_Status m3d_gpu_renderer_begin_frame(M3D_GpuRenderer *renderer);
M3D_API M3D_Status m3d_gpu_renderer_end_frame(M3D_GpuRenderer *renderer);
M3D_API M3D_Status m3d_gpu_renderer_set_viewport(M3D_GpuRenderer *renderer,
                                                         int32_t x,
                                                         int32_t y,
                                                         uint32_t width,
                                                         uint32_t height);
M3D_API M3D_Status m3d_gpu_renderer_set_wireframe(M3D_GpuRenderer *renderer, int enabled);
M3D_API M3D_Status m3d_gpu_renderer_set_ambient(M3D_GpuRenderer *renderer, float intensity);
M3D_API M3D_Status m3d_gpu_renderer_set_directional_light(M3D_GpuRenderer *renderer,
                                                                  M3D_Vec3 direction,
                                                                  M3D_Vec3 color,
                                                                  float intensity);
M3D_API M3D_Status m3d_gpu_renderer_set_point_light(M3D_GpuRenderer *renderer,
                                                            uint32_t slot,
                                                            const M3D_PointLight *light);
M3D_API M3D_Status m3d_gpu_renderer_clear_point_lights(M3D_GpuRenderer *renderer);
M3D_API M3D_Status m3d_gpu_mesh_create(M3D_GpuRenderer *renderer,
                                              const M3D_Mesh *mesh,
                                              M3D_GpuMesh **out_mesh);
M3D_API void m3d_gpu_mesh_destroy(M3D_GpuMesh *mesh);
M3D_API M3D_Status m3d_gpu_texture_create(M3D_GpuRenderer *renderer,
                                                  uint32_t width,
                                                  uint32_t height,
                                                  const uint32_t *argb_pixels,
                                                  int linear_data,
                                                  M3D_GpuTexture **out_texture);
M3D_API void m3d_gpu_texture_destroy(M3D_GpuTexture *texture);
M3D_API M3D_Status m3d_gpu_renderer_draw_mesh(M3D_GpuRenderer *renderer,
                                                      const M3D_GpuMesh *mesh,
                                                      const M3D_Transform *transform,
                                                      const M3D_Camera *camera,
                                                      const M3D_GpuMaterial *material);

#ifdef __cplusplus
}
#endif
#endif
