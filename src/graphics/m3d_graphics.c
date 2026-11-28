#include "m3d.h"
#include <ctype.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define M3D_EPSILON 1.0e-7f
#define M3D_MAX_PIXELS 16777216u
#define M3D_MAX_DIMENSION 16384u
#define M3D_MAX_MIP_LEVELS 15u
#define M3D_PI 3.14159265358979323846f
static float clampf(float value, float low, float high) {
    return value < low ? low : (value > high ? high : value);
}
static float clamp01(float value) {
    if (!(value > 0.0f))
        return 0.0f;
    if (value >= 1.0f)
        return 1.0f;
    return value;
}

typedef struct M3D_TextureLevel {
    uint32_t width, height;
    uint32_t *pixels;
} M3D_TextureLevel;
typedef struct ScreenVertex ScreenVertex;
struct M3D_Texture {
    uint32_t mip_count;
    size_t memory_bytes;
    int linear_data;
    M3D_TextureLevel levels[M3D_MAX_MIP_LEVELS];
};
struct M3D_Renderer {
    uint32_t width, height;
    uint32_t *pixels;
    float *depth;
    int32_t vx, vy;
    uint32_t vw, vh;
    int depth_test, culling, blending, wireframe, in_frame;
    M3D_ShadingMode shading;
    M3D_TextureFilter filter;
    float ambient, light_intensity;
    M3D_Vec3 light_direction;
    M3D_PointLight point_lights[M3D_MAX_POINT_LIGHTS];
    uint32_t point_light_mask;
    float *shadow_depth;
    uint32_t shadow_size;
    ScreenVertex *vertex_cache;
    size_t vertex_cache_capacity;
    M3D_Vec4 *shadow_vertex_cache;
    size_t shadow_vertex_cache_capacity;
    M3D_Mat4 shadow_view_projection;
    int shadow_active, shadow_enabled;
    M3D_RendererStats stats;
};
struct ScreenVertex {
    float x, y, z, inv_w;
    float clip_x, clip_y, clip_z, clip_w;
    float u, v;
    M3D_Vec3 normal;
    M3D_Vec3 world;
    M3D_Vec4 color;
    int valid;
};
typedef struct NormalTransform {
    float cx, sx, cy, sy, cz, sz;
    float inv_x, inv_y, inv_z;
} NormalTransform;
typedef struct TextureSampler {
    const M3D_Renderer *renderer;
    const M3D_Texture *texture;
    float lod;
    float offset_u, offset_v;
    int mode;
} TextureSampler;

static M3D_Status gfx_error(M3D_Status s, const char *msg) {
    m3d_set_last_error(msg);
    return s;
}
static int finitef(float v) {
    return isfinite(v) != 0;
}
static int valid_bool(int v) {
    return v == 0 || v == 1;
}
static int matrix_finite(M3D_Mat4 m) {
    unsigned i;
    for (i = 0; i < 16; i++)
        if (!finitef(m.m[i]))
            return 0;
    return 1;
}
static M3D_Status alloc_buffers(uint32_t w, uint32_t h, uint32_t **pixels, float **depth) {
    uint64_t count = (uint64_t)w * (uint64_t)h;
    if (w == 0 || h == 0 || w > M3D_MAX_DIMENSION || h > M3D_MAX_DIMENSION ||
        count > M3D_MAX_PIXELS)
        return gfx_error(M3D_ERROR_OUT_OF_RANGE, "framebuffer dimensions exceed supported limits");
    *pixels = (uint32_t *)malloc((size_t)count * sizeof(uint32_t));
    *depth = (float *)malloc((size_t)count * sizeof(float));
    if (!*pixels || !*depth) {
        free(*pixels);
        free(*depth);
        *pixels = NULL;
        *depth = NULL;
        return gfx_error(M3D_ERROR_OUT_OF_MEMORY, "framebuffer allocation failed");
    }
    return M3D_OK;
}
static M3D_Vec4 unpack_color(uint32_t p) {
    M3D_Vec4 c = {(float)((p >> 16) & 255u) / 255.0f,
                  (float)((p >> 8) & 255u) / 255.0f,
                  (float)(p & 255u) / 255.0f,
                  (float)((p >> 24) & 255u) / 255.0f};
    return c;
}
static uint32_t pack_color(M3D_Vec4 c) {
    uint32_t r = (uint32_t)(clamp01(c.x) * 255.0f + 0.5f),
             g = (uint32_t)(clamp01(c.y) * 255.0f + 0.5f),
             b = (uint32_t)(clamp01(c.z) * 255.0f + 0.5f),
             a = (uint32_t)(clamp01(c.w) * 255.0f + 0.5f);
    return M3D_COLOR_ARGB(a, r, g, b);
}
static M3D_Vec3 vec3_scale(M3D_Vec3 a, float s) {
    return (M3D_Vec3){a.x * s, a.y * s, a.z * s};
}
static float vec3_dot(M3D_Vec3 a, M3D_Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
static M3D_Vec3 vec3_normalize_or(M3D_Vec3 v, M3D_Vec3 fallback) {
    float l = sqrtf(vec3_dot(v, v));
    return (finitef(l) && l > M3D_EPSILON) ? vec3_scale(v, 1.0f / l) : fallback;
}
static M3D_Vec4 mat4_mul_v4(M3D_Mat4 m, M3D_Vec4 v) {
    M3D_Vec4 r;
    r.x = m.m[0] * v.x + m.m[4] * v.y + m.m[8] * v.z + m.m[12] * v.w;
    r.y = m.m[1] * v.x + m.m[5] * v.y + m.m[9] * v.z + m.m[13] * v.w;
    r.z = m.m[2] * v.x + m.m[6] * v.y + m.m[10] * v.z + m.m[14] * v.w;
    r.w = m.m[3] * v.x + m.m[7] * v.y + m.m[11] * v.z + m.m[15] * v.w;
    return r;
}
static NormalTransform normal_transform_create(const M3D_Transform *t) {
    NormalTransform n;
    n.cx = cosf(t->rotation.x);
    n.sx = sinf(t->rotation.x);
    n.cy = cosf(t->rotation.y);
    n.sy = sinf(t->rotation.y);
    n.cz = cosf(t->rotation.z);
    n.sz = sinf(t->rotation.z);
    n.inv_x = 1.0f / t->scale.x;
    n.inv_y = 1.0f / t->scale.y;
    n.inv_z = 1.0f / t->scale.z;
    return n;
}
static M3D_Vec3 transform_normal(M3D_Vec3 v, const NormalTransform *t) {
    M3D_Vec3 q = {v.x * t->inv_x, v.y * t->inv_y, v.z * t->inv_z};
    M3D_Vec3 rx = {q.x, t->cx * q.y - t->sx * q.z, t->sx * q.y + t->cx * q.z};
    M3D_Vec3 ry = {t->cy * rx.x + t->sy * rx.z, rx.y, -t->sy * rx.x + t->cy * rx.z};
    M3D_Vec3 rz = {t->cz * ry.x - t->sz * ry.y, t->sz * ry.x + t->cz * ry.y, ry.z};
    return vec3_normalize_or(rz, (M3D_Vec3){0, 1, 0});
}
static M3D_Status reserve_array(
    void **memory, size_t *capacity, size_t required, size_t item_size, const char *message) {
    size_t next;
    void *resized;
    if (required <= *capacity)
        return M3D_OK;
    if (item_size == 0 || required > SIZE_MAX / item_size)
        return gfx_error(M3D_ERROR_OUT_OF_RANGE, message);
    next = *capacity ? *capacity : 64u;
    while (next < required) {
        if (next > SIZE_MAX / 2u) {
            next = required;
            break;
        }
        next *= 2u;
    }
    if (next > SIZE_MAX / item_size)
        next = required;
    resized = realloc(*memory, next * item_size);
    if (!resized)
        return gfx_error(M3D_ERROR_OUT_OF_MEMORY, message);
    *memory = resized;
    *capacity = next;
    return M3D_OK;
}
static float edge(float ax, float ay, float bx, float by, float px, float py) {
    return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}
static int in_bounds(const M3D_Renderer *r, int x, int y) {
    return x >= r->vx && y >= r->vy && (uint32_t)x < (uint32_t)r->vx + r->vw &&
           (uint32_t)y < (uint32_t)r->vy + r->vh;
}
static void put_overlay_pixel(M3D_Renderer *r, int x, int y, uint32_t color) {
    size_t at;
    M3D_Vec4 src, dst;
    float alpha;
    if (!in_bounds(r, x, y) || x < 0 || y < 0 || (uint32_t)x >= r->width ||
        (uint32_t)y >= r->height)
        return;
    at = (size_t)(uint32_t)y * r->width + (uint32_t)x;
    if (r->blending) {
        src = unpack_color(color);
        alpha = src.w;
        if (alpha < 1.0f) {
            dst = unpack_color(r->pixels[at]);
            src.x = src.x * alpha + dst.x * (1.0f - alpha);
            src.y = src.y * alpha + dst.y * (1.0f - alpha);
            src.z = src.z * alpha + dst.z * (1.0f - alpha);
            src.w = alpha + dst.w * (1.0f - alpha);
            color = pack_color(src);
        }
    }
    r->pixels[at] = color;
    r->stats.pixels_written++;
}

static void put_overlay_span(M3D_Renderer *r, int64_t left, int64_t right, int64_t y, uint32_t color) {
    int64_t min_x = r->vx;
    int64_t max_x = (int64_t)r->vx + r->vw - 1;
    int64_t min_y = r->vy;
    int64_t max_y = (int64_t)r->vy + r->vh - 1;
    int64_t x;
    if (min_x < 0) min_x = 0;
    if (min_y < 0) min_y = 0;
    if (max_x >= (int64_t)r->width) max_x = (int64_t)r->width - 1;
    if (max_y >= (int64_t)r->height) max_y = (int64_t)r->height - 1;
    if (y < min_y || y > max_y)
        return;
    if (left < min_x) left = min_x;
    if (right > max_x) right = max_x;
    for (x = left; x <= right; ++x)
        put_overlay_pixel(r, (int)x, (int)y, color);
}

M3D_Status m3d_renderer_create(const M3D_RendererDesc *d, M3D_Renderer **out) {
    M3D_Renderer *r;
    if (!out)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT, "renderer_create: output pointer is required");
    *out = NULL;
    if (!d)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT, "renderer_create: descriptor is required");
    if (!valid_bool(d->depth_test) || !valid_bool(d->backface_culling) ||
        !valid_bool(d->blending) || !valid_bool(d->wireframe))
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT, "renderer_create: switches must be 0 or 1");
    r = (M3D_Renderer *)calloc(1, sizeof(*r));
    if (!r)
        return gfx_error(M3D_ERROR_OUT_OF_MEMORY, "renderer allocation failed");
    {
        M3D_Status ast = alloc_buffers(d->width, d->height, &r->pixels, &r->depth);
        if (ast != M3D_OK) {
            free(r);
            return ast;
        }
    }
    r->width = d->width;
    r->height = d->height;
    r->vx = 0;
    r->vy = 0;
    r->vw = d->width;
    r->vh = d->height;
    r->depth_test = d->depth_test;
    r->culling = d->backface_culling;
    r->blending = d->blending;
    r->wireframe = d->wireframe;
    r->shading = M3D_SHADE_LAMBERT;
    r->filter = M3D_FILTER_NEAREST;
    r->ambient = 0.25f;
    r->light_intensity = 0.9f;
    r->light_direction = vec3_normalize_or((M3D_Vec3){-0.5f, -1.0f, -0.4f}, (M3D_Vec3){0, -1, 0});
    (void)m3d_renderer_begin_frame(r, d->clear_color);
    r->in_frame = 0;
    *out = r;
    return M3D_OK;
}
void m3d_renderer_destroy(M3D_Renderer *r) {
    if (!r)
        return;
    free(r->pixels);
    free(r->depth);
    free(r->shadow_depth);
    free(r->vertex_cache);
    free(r->shadow_vertex_cache);
    free(r);
}
M3D_Status m3d_renderer_resize(M3D_Renderer *r, uint32_t w, uint32_t h) {
    uint32_t *p = NULL;
    float *z = NULL;
    M3D_Status ast;
    if (!r)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT, "renderer_resize: renderer is null");
    if (r->in_frame)
        return gfx_error(M3D_ERROR_INVALID_STATE,
                         "renderer_resize: end the active frame before resizing");
    ast = alloc_buffers(w, h, &p, &z);
    if (ast != M3D_OK)
        return ast;
    free(r->pixels);
    free(r->depth);
    r->pixels = p;
    r->depth = z;
    r->width = w;
    r->height = h;
    r->vx = 0;
    r->vy = 0;
    r->vw = w;
    r->vh = h;
    return M3D_OK;
}
M3D_Status m3d_renderer_begin_frame(M3D_Renderer *r, uint32_t clear) {
    size_t count, i;
    if (!r || !r->pixels || r->in_frame)
        return gfx_error(M3D_ERROR_INVALID_STATE,
                         "begin_frame: renderer null or frame already active");
    count = (size_t)r->width * r->height;
    for (i = 0; i < count; i++) {
        r->pixels[i] = clear;
        r->depth[i] = FLT_MAX;
    }
    r->stats.draw_calls = 0;
    r->stats.triangles_submitted = 0;
    r->stats.triangles_drawn = 0;
    r->stats.triangles_culled = 0;
    r->stats.pixels_written = 0;
    r->in_frame = 1;
    return M3D_OK;
}
M3D_Status m3d_renderer_end_frame(M3D_Renderer *r) {
    if (!r || !r->in_frame)
        return gfx_error(M3D_ERROR_INVALID_STATE, "end_frame: no frame is active");
    r->in_frame = 0;
    r->stats.frame_index++;
    return M3D_OK;
}
M3D_Status
m3d_renderer_set_viewport(M3D_Renderer *r, int32_t x, int32_t y, uint32_t w, uint32_t h) {
    if (!r || x < 0 || y < 0 || w == 0 || h == 0 || (uint64_t)(uint32_t)x + w > r->width ||
        (uint64_t)(uint32_t)y + h > r->height)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "set_viewport: rectangle must be positive and fit inside framebuffer");
    r->vx = x;
    r->vy = y;
    r->vw = w;
    r->vh = h;
    return M3D_OK;
}
M3D_Status m3d_renderer_set_culling(M3D_Renderer *r, int v) {
    if (!r || !valid_bool(v))
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "set_culling: renderer and boolean 0/1 value required");
    r->culling = v;
    return M3D_OK;
}
M3D_Status m3d_renderer_set_depth_test(M3D_Renderer *r, int v) {
    if (!r || !valid_bool(v))
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "set_depth_test: renderer and boolean 0/1 value required");
    r->depth_test = v;
    return M3D_OK;
}
M3D_Status m3d_renderer_set_blending(M3D_Renderer *r, int v) {
    if (!r || !valid_bool(v))
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "set_blending: renderer and boolean 0/1 value required");
    r->blending = v;
    return M3D_OK;
}
M3D_Status m3d_renderer_set_wireframe(M3D_Renderer *r, int v) {
    if (!r || !valid_bool(v))
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "set_wireframe: renderer and boolean 0/1 value required");
    r->wireframe = v;
    return M3D_OK;
}
M3D_Status m3d_renderer_set_shading_mode(M3D_Renderer *r, M3D_ShadingMode m) {
    if (!r || (m != M3D_SHADE_UNLIT && m != M3D_SHADE_LAMBERT && m != M3D_SHADE_PBR))
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT, "set_shading_mode: unsupported shading mode");
    r->shading = m;
    return M3D_OK;
}
M3D_Status m3d_renderer_set_texture_filter(M3D_Renderer *r, M3D_TextureFilter f) {
    if (!r || (f != M3D_FILTER_NEAREST && f != M3D_FILTER_LINEAR && f != M3D_FILTER_TRILINEAR &&
               f != M3D_FILTER_ANISOTROPIC_4X))
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "set_texture_filter: unsupported texture filter");
    r->filter = f;
    return M3D_OK;
}
M3D_Status m3d_renderer_set_ambient_light(M3D_Renderer *r, float v) {
    if (!r || !finitef(v) || v < 0 || v > 4)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "set_ambient_light: intensity must be finite and in [0,4]");
    r->ambient = v;
    return M3D_OK;
}
M3D_Status m3d_renderer_set_directional_light(M3D_Renderer *r, M3D_Vec3 d, float intensity) {
    double l;
    if (!r || !finitef(d.x) || !finitef(d.y) || !finitef(d.z) || !finitef(intensity) ||
        intensity < 0 || intensity > 8)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "set_directional_light: finite direction and intensity in [0,8] required");
    l = hypot(hypot((double)d.x, (double)d.y), (double)d.z);
    if (!isfinite(l) || l < (double)M3D_EPSILON)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "set_directional_light: direction length must be finite and non-zero");
    r->light_direction =
        (M3D_Vec3){(float)((double)d.x / l), (float)((double)d.y / l), (float)((double)d.z / l)};
    r->light_intensity = intensity;
    return M3D_OK;
}
M3D_Status m3d_renderer_set_point_light(M3D_Renderer *r,
                                         uint32_t slot,
                                         const M3D_PointLight *light) {
    if (!r || !light || slot >= M3D_MAX_POINT_LIGHTS ||
        !finitef(light->position.x) || !finitef(light->position.y) ||
        !finitef(light->position.z) || !finitef(light->color.x) ||
        !finitef(light->color.y) || !finitef(light->color.z) ||
        light->color.x < 0.0f || light->color.y < 0.0f || light->color.z < 0.0f ||
        !finitef(light->intensity) || light->intensity < 0.0f || light->intensity > 100000.0f ||
        !finitef(light->range) || light->range <= 0.0f || light->range > 1000000.0f)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "set_point_light: valid slot, finite values and positive range required");
    r->point_lights[slot] = *light;
    r->point_light_mask |= 1u << slot;
    return M3D_OK;
}
M3D_Status m3d_renderer_clear_point_lights(M3D_Renderer *r) {
    if (!r)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT, "clear_point_lights: renderer is required");
    r->point_light_mask = 0;
    memset(r->point_lights, 0, sizeof(r->point_lights));
    return M3D_OK;
}

static void shadow_raster_triangle(M3D_Renderer *r, const M3D_Vec4 clip[3]) {
    float sx[3], sy[3], sz[3], area, minxf, maxxf, minyf, maxyf;
    int minx, maxx, miny, maxy, x, y, k;
    uint32_t n = r->shadow_size;
    for (k = 0; k < 3; k++) {
        float inv;
        if (!finitef(clip[k].w) || clip[k].w <= M3D_EPSILON)
            return;
        inv = 1.0f / clip[k].w;
        sx[k] = (clip[k].x * inv * .5f + .5f) * (float)n;
        sy[k] = (1.0f - (clip[k].y * inv * .5f + .5f)) * (float)n;
        sz[k] = clip[k].z * inv * .5f + .5f;
        if (!finitef(sx[k]) || !finitef(sy[k]) || !finitef(sz[k]) || sz[k] < 0.0f || sz[k] > 1.0f)
            return;
    }
    area = edge(sx[0], sy[0], sx[1], sy[1], sx[2], sy[2]);
    if (!finitef(area) || fabsf(area) < 1.0e-6f)
        return;
    minxf = fmaxf(0.0f, fminf(sx[0], fminf(sx[1], sx[2])));
    maxxf = fminf((float)n - 1.0f, fmaxf(sx[0], fmaxf(sx[1], sx[2])));
    minyf = fmaxf(0.0f, fminf(sy[0], fminf(sy[1], sy[2])));
    maxyf = fminf((float)n - 1.0f, fmaxf(sy[0], fmaxf(sy[1], sy[2])));
    if (minxf > maxxf || minyf > maxyf)
        return;
    minx = (int)floorf(minxf);
    maxx = (int)ceilf(maxxf);
    miny = (int)floorf(minyf);
    maxy = (int)ceilf(maxyf);
    for (y = miny; y <= maxy; y++)
        for (x = minx; x <= maxx; x++) {
            float px = (float)x + .5f, py = (float)y + .5f;
            float a = edge(sx[1], sy[1], sx[2], sy[2], px, py) / area;
            float b = edge(sx[2], sy[2], sx[0], sy[0], px, py) / area;
            float c = 1.0f - a - b;
            if (a >= -1.0e-6f && b >= -1.0e-6f && c >= -1.0e-6f) {
                float z = a * sz[0] + b * sz[1] + c * sz[2];
                size_t at = (size_t)(uint32_t)y * n + (uint32_t)x;
                if (z < r->shadow_depth[at])
                    r->shadow_depth[at] = z;
            }
        }
}
M3D_Status m3d_renderer_shadow_begin(M3D_Renderer *r, M3D_Mat4 light_vp, uint32_t map_size) {
    uint64_t count;
    float *depth;
    size_t i;
    if (!r || r->in_frame || r->shadow_active)
        return gfx_error(M3D_ERROR_INVALID_STATE,
                         "shadow_begin: renderer must be outside a frame and shadow pass");
    if (!matrix_finite(light_vp) || map_size < 32u || map_size > 2048u)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "shadow_begin: finite light matrix and map size in [32,2048] required");
    count = (uint64_t)map_size * (uint64_t)map_size;
    if (count > 4194304u)
        return gfx_error(M3D_ERROR_OUT_OF_RANGE, "shadow_begin: shadow map exceeds pixel limit");
    if (r->shadow_size != map_size) {
        depth = (float *)malloc((size_t)count * sizeof(*depth));
        if (!depth)
            return gfx_error(M3D_ERROR_OUT_OF_MEMORY,
                             "shadow_begin: shadow depth allocation failed");
        free(r->shadow_depth);
        r->shadow_depth = depth;
        r->shadow_size = map_size;
    }
    for (i = 0; i < (size_t)count; i++)
        r->shadow_depth[i] = FLT_MAX;
    r->shadow_view_projection = light_vp;
    r->shadow_active = 1;
    r->shadow_enabled = 0;
    return M3D_OK;
}
M3D_Status
m3d_renderer_shadow_draw_mesh(M3D_Renderer *r, const M3D_Mesh *mesh, const M3D_Transform *t) {
    const M3D_Vertex *verts;
    const uint32_t *indices;
    M3D_MeshInfo info;
    M3D_Mat4 model, mvp;
    uint32_t i;
    M3D_Status st;
    if (!r || !mesh || !t || !r->shadow_active)
        return gfx_error(M3D_ERROR_INVALID_STATE,
                         "shadow_draw_mesh: active shadow pass, mesh and transform required");
    if (!finitef(t->position.x) || !finitef(t->position.y) || !finitef(t->position.z) ||
        !finitef(t->rotation.x) || !finitef(t->rotation.y) || !finitef(t->rotation.z) ||
        !finitef(t->scale.x) || !finitef(t->scale.y) || !finitef(t->scale.z) ||
        fabsf(t->scale.x) < M3D_EPSILON || fabsf(t->scale.y) < M3D_EPSILON ||
        fabsf(t->scale.z) < M3D_EPSILON)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT, "shadow_draw_mesh: invalid transform");
    if (m3d_mesh_get_info(mesh, &info) != M3D_OK ||
        m3d_mesh_get_data(mesh, &verts, &indices) != M3D_OK)
        return M3D_ERROR_INVALID_STATE;
    st = reserve_array((void **)&r->shadow_vertex_cache,
                       &r->shadow_vertex_cache_capacity,
                       info.vertex_count,
                       sizeof(*r->shadow_vertex_cache),
                       "shadow_draw_mesh: vertex cache allocation failed");
    if (st != M3D_OK)
        return st;
    model = m3d_transform_matrix(t);
    mvp = m3d_mat4_multiply(r->shadow_view_projection, model);
    for (i = 0; i < info.vertex_count; i++) {
        const M3D_Vec3 p = verts[i].position;
        M3D_Vec4 clip = mat4_mul_v4(mvp, (M3D_Vec4){p.x, p.y, p.z, 1.0f});
        if (!finitef(clip.x) || !finitef(clip.y) || !finitef(clip.z) || !finitef(clip.w) ||
            clip.w <= M3D_EPSILON)
            clip.w = 0.0f;
        r->shadow_vertex_cache[i] = clip;
    }
    for (i = 0; i < info.index_count; i += 3u) {
        M3D_Vec4 clip[3];
        clip[0] = r->shadow_vertex_cache[indices[i]];
        clip[1] = r->shadow_vertex_cache[indices[i + 1u]];
        clip[2] = r->shadow_vertex_cache[indices[i + 2u]];
        if (clip[0].w > M3D_EPSILON && clip[1].w > M3D_EPSILON && clip[2].w > M3D_EPSILON)
            shadow_raster_triangle(r, clip);
    }
    return M3D_OK;
}
M3D_Status m3d_renderer_shadow_end(M3D_Renderer *r) {
    if (!r || !r->shadow_active)
        return gfx_error(M3D_ERROR_INVALID_STATE, "shadow_end: no active shadow pass");
    r->shadow_active = 0;
    r->shadow_enabled = 1;
    return M3D_OK;
}
void m3d_renderer_shadow_disable(M3D_Renderer *r) {
    if (r) {
        r->shadow_active = 0;
        r->shadow_enabled = 0;
    }
}
static float shadow_visibility(const M3D_Renderer *r, M3D_Vec3 world) {
    M3D_Vec4 clip;
    float inv, u, v, z;
    int cx, cy, dx, dy, lit = 0, total = 0;
    uint32_t n;
    if (!r || !r->shadow_enabled || !r->shadow_depth || !r->shadow_size)
        return 1.0f;
    clip = mat4_mul_v4(r->shadow_view_projection, (M3D_Vec4){world.x, world.y, world.z, 1.0f});
    if (!finitef(clip.w) || clip.w <= M3D_EPSILON)
        return 1.0f;
    inv = 1.0f / clip.w;
    u = clip.x * inv * .5f + .5f;
    v = clip.y * inv * .5f + .5f;
    z = clip.z * inv * .5f + .5f;
    if (u <= 0.002f || u >= .998f || v <= .002f || v >= .998f || z <= 0.0f || z >= 1.0f)
        return 1.0f;
    n = r->shadow_size;
    cx = (int)(u * (float)n);
    cy = (int)((1.0f - v) * (float)n);
    for (dy = -1; dy <= 1; dy++)
        for (dx = -1; dx <= 1; dx++) {
            int sx = cx + dx, sy = cy + dy;
            if (sx >= 0 && sy >= 0 && (uint32_t)sx < n && (uint32_t)sy < n) {
                float closest = r->shadow_depth[(size_t)(uint32_t)sy * n + (uint32_t)sx];
                if (closest == FLT_MAX || z - .0023f <= closest)
                    lit++;
                total++;
            }
        }
    if (total == 0)
        return 1.0f;
    return 1.0f - .58f * (1.0f - (float)lit / (float)total);
}
static float srgb_to_linear(float c) {
    c = clamp01(c);
    return c <= 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
}
static float linear_to_srgb(float c) {
    c = fmaxf(0.0f, c);
    return c <= 0.0031308f ? 12.92f * c : 1.055f * powf(c, 1.0f / 2.4f) - 0.055f;
}
static float aces_filmic(float x) {
    x = fmaxf(0.0f, x);
    return clamp01((x * (2.51f * x + 0.03f)) / (x * (2.43f * x + 0.59f) + 0.14f));
}
static M3D_Vec4
sample_level(const M3D_Renderer *r, const M3D_TextureLevel *t, float u, float v, int force_linear) {
    if (!t || !t->pixels || !t->width || !t->height)
        return (M3D_Vec4){1, 1, 1, 1};
    u = clamp01(u);
    v = clamp01(v);
    if (!force_linear && r->filter == M3D_FILTER_NEAREST) {
        uint32_t x = (uint32_t)(u * (float)(t->width - 1u) + 0.5f),
                 y = (uint32_t)((1.0f - v) * (float)(t->height - 1u) + 0.5f);
        return unpack_color(t->pixels[(size_t)y * t->width + x]);
    }
    {
        float fx = u * (float)(t->width - 1u), fy = (1.0f - v) * (float)(t->height - 1u);
        uint32_t x0 = (uint32_t)fx, y0 = (uint32_t)fy, x1 = x0 + 1u < t->width ? x0 + 1u : x0,
                 y1 = y0 + 1u < t->height ? y0 + 1u : y0;
        float tx = fx - (float)x0, ty = fy - (float)y0;
        M3D_Vec4 a = unpack_color(t->pixels[(size_t)y0 * t->width + x0]),
                 b = unpack_color(t->pixels[(size_t)y0 * t->width + x1]),
                 c = unpack_color(t->pixels[(size_t)y1 * t->width + x0]),
                 d = unpack_color(t->pixels[(size_t)y1 * t->width + x1]), o;
        o.x = (a.x + (b.x - a.x) * tx) * (1 - ty) + (c.x + (d.x - c.x) * tx) * ty;
        o.y = (a.y + (b.y - a.y) * tx) * (1 - ty) + (c.y + (d.y - c.y) * tx) * ty;
        o.z = (a.z + (b.z - a.z) * tx) * (1 - ty) + (c.z + (d.z - c.z) * tx) * ty;
        o.w = (a.w + (b.w - a.w) * tx) * (1 - ty) + (c.w + (d.w - c.w) * tx) * ty;
        return o;
    }
}
static M3D_Vec4
sample_trilinear(const M3D_Renderer *r, const M3D_Texture *t, float u, float v, float lod) {
    uint32_t lo, hi;
    float f;
    M3D_Vec4 a, b;
    if (!t || !t->mip_count)
        return (M3D_Vec4){1, 1, 1, 1};
    lod = clampf(lod, 0.0f, (float)(t->mip_count - 1u));
    lo = (uint32_t)floorf(lod);
    hi = lo + 1u < t->mip_count ? lo + 1u : lo;
    f = lod - (float)lo;
    a = sample_level(r, &t->levels[lo], u, v, 1);
    if (hi == lo)
        return a;
    b = sample_level(r, &t->levels[hi], u, v, 1);
    return (M3D_Vec4){
        a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f, a.z + (b.z - a.z) * f, a.w + (b.w - a.w) * f};
}
static TextureSampler texture_sampler_create(
    const M3D_Renderer *r, const M3D_Texture *t, float dudx, float dudy, float dvdx, float dvdy) {
    TextureSampler sampler;
    float lx, ly, major, minor;
    sampler.renderer = r;
    sampler.texture = t;
    sampler.lod = 0.0f;
    sampler.offset_u = 0.0f;
    sampler.offset_v = 0.0f;
    sampler.mode = 0;
    if (!t || !t->mip_count)
        return sampler;
    if (r->filter == M3D_FILTER_NEAREST || r->filter == M3D_FILTER_LINEAR) {
        sampler.mode = 1;
        return sampler;
    }
    lx = hypotf(dudx * (float)t->levels[0].width, dvdx * (float)t->levels[0].height);
    ly = hypotf(dudy * (float)t->levels[0].width, dvdy * (float)t->levels[0].height);
    if (r->filter == M3D_FILTER_ANISOTROPIC_4X) {
        major = fmaxf(lx, ly);
        minor = fmaxf(1.0f, fminf(lx, ly));
        if (major > minor * 1.35f) {
            sampler.mode = 3;
            sampler.lod = log2f(minor);
            sampler.offset_u = (lx >= ly ? dudx : dudy) * 0.25f;
            sampler.offset_v = (lx >= ly ? dvdx : dvdy) * 0.25f;
            return sampler;
        }
    }
    sampler.mode = 2;
    sampler.lod = log2f(fmaxf(1.0f, fmaxf(lx, ly)));
    return sampler;
}
static M3D_Vec4 texture_sampler_sample(const TextureSampler *sampler, float u, float v) {
    const M3D_Texture *t = sampler->texture;
    const M3D_Renderer *r = sampler->renderer;
    if (sampler->mode == 0 || !t || !t->mip_count)
        return (M3D_Vec4){1, 1, 1, 1};
    if (sampler->mode == 1)
        return sample_level(r, &t->levels[0], u, v, 0);
    if (sampler->mode == 2)
        return sample_trilinear(r, t, u, v, sampler->lod);
    {
        M3D_Vec4 acc = {0, 0, 0, 0};
        int i;
        for (i = 0; i < 4; i++) {
            float offset = (float)i - 1.5f;
            M3D_Vec4 q = sample_trilinear(
                r, t, u + sampler->offset_u * offset, v + sampler->offset_v * offset, sampler->lod);
            acc.x += q.x * 0.25f;
            acc.y += q.y * 0.25f;
            acc.z += q.z * 0.25f;
            acc.w += q.w * 0.25f;
        }
        return acc;
    }
}
static M3D_Vec3 v3_add(M3D_Vec3 a, M3D_Vec3 b) {
    return (M3D_Vec3){a.x + b.x, a.y + b.y, a.z + b.z};
}
static M3D_Vec3 v3_mul(M3D_Vec3 a, M3D_Vec3 b) {
    return (M3D_Vec3){a.x * b.x, a.y * b.y, a.z * b.z};
}
static M3D_Vec3 v3_mix(M3D_Vec3 a, M3D_Vec3 b, float f) {
    return (M3D_Vec3){a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f, a.z + (b.z - a.z) * f};
}
static float one_minus_pow5(float value) {
    float x = 1.0f - clamp01(value);
    float x2 = x * x;
    return x2 * x2 * x;
}
static M3D_Vec3 fresnel_schlick(float cos_theta, M3D_Vec3 f0) {
    float f = one_minus_pow5(cos_theta);
    return (M3D_Vec3){f0.x + (1.0f - f0.x) * f, f0.y + (1.0f - f0.y) * f, f0.z + (1.0f - f0.z) * f};
}
static float distribution_ggx(float ndoth, float roughness) {
    float a = roughness * roughness, a2 = a * a, d = (ndoth * ndoth) * (a2 - 1.0f) + 1.0f;
    return a2 / fmaxf(M3D_PI * d * d, 1.0e-5f);
}
static float geometry_schlick_ggx(float ndotv, float roughness) {
    float k = (roughness + 1.0f);
    k = (k * k) * .125f;
    return ndotv / fmaxf(ndotv * (1.0f - k) + k, 1.0e-5f);
}
static M3D_Vec3 pbr_direct_light(M3D_Vec3 albedo,
                                      M3D_Vec3 n,
                                      M3D_Vec3 view,
                                      M3D_Vec3 light,
                                      M3D_Vec3 radiance,
                                      float roughness,
                                      float metallic) {
    M3D_Vec3 h, f0, f, ks, kd, diff, spec;
    float ndotl, ndotv, ndoth, vdoth, d, g;
    light = vec3_normalize_or(light, (M3D_Vec3){0, 1, 0});
    view = vec3_normalize_or(view, (M3D_Vec3){0, 0, 1});
    h = vec3_normalize_or(v3_add(light, view), n);
    ndotl = fmaxf(0.0f, vec3_dot(n, light));
    ndotv = fmaxf(0.001f, vec3_dot(n, view));
    ndoth = fmaxf(0.0f, vec3_dot(n, h));
    vdoth = fmaxf(0.0f, vec3_dot(view, h));
    roughness = clampf(roughness, .045f, 1.0f);
    metallic = clampf(metallic, 0.0f, 1.0f);
    f0 = v3_mix((M3D_Vec3){.04f, .04f, .04f}, albedo, metallic);
    f = fresnel_schlick(vdoth, f0);
    d = distribution_ggx(ndoth, roughness);
    g = geometry_schlick_ggx(ndotv, roughness) *
        geometry_schlick_ggx(fmaxf(.001f, ndotl), roughness);
    spec = vec3_scale(f, d * g / fmaxf(4.0f * ndotv * fmaxf(.001f, ndotl), 1.0e-4f));
    ks = f;
    kd = (M3D_Vec3){
        (1.0f - ks.x) * (1.0f - metallic),
        (1.0f - ks.y) * (1.0f - metallic),
        (1.0f - ks.z) * (1.0f - metallic)};
    diff = (M3D_Vec3){
        kd.x * albedo.x / M3D_PI,
        kd.y * albedo.y / M3D_PI,
        kd.z * albedo.z / M3D_PI};
    return v3_mul(vec3_scale(v3_add(diff, spec), ndotl), radiance);
}
static M3D_Vec3 pbr_layered_direct_light(M3D_Vec3 albedo,
                                            M3D_Vec3 normal,
                                            M3D_Vec3 view,
                                            M3D_Vec3 light,
                                            M3D_Vec3 radiance,
                                            float roughness,
                                            float metallic,
                                            float clearcoat,
                                            float sheen) {
    M3D_Vec3 result = pbr_direct_light(albedo, normal, view, light, radiance, roughness, metallic);
    float ndotl, ndotv, ndoth, vdoth;
    M3D_Vec3 half_vector;
    normal = vec3_normalize_or(normal, (M3D_Vec3){0, 1, 0});
    view = vec3_normalize_or(view, (M3D_Vec3){0, 0, 1});
    light = vec3_normalize_or(light, (M3D_Vec3){0, 1, 0});
    ndotl = fmaxf(0.0f, vec3_dot(normal, light));
    ndotv = fmaxf(0.001f, vec3_dot(normal, view));
    if (ndotl <= 0.0f)
        return result;
    half_vector = vec3_normalize_or(v3_add(light, view), normal);
    ndoth = fmaxf(0.0f, vec3_dot(normal, half_vector));
    vdoth = fmaxf(0.0f, vec3_dot(view, half_vector));
    if (clearcoat > 0.001f) {
        const float coat_roughness = 0.22f;
        float distribution = distribution_ggx(ndoth, coat_roughness);
        float geometry = geometry_schlick_ggx(ndotv, coat_roughness) *
                         geometry_schlick_ggx(ndotl, coat_roughness);
        float fresnel = 0.04f + 0.96f * one_minus_pow5(vdoth);
        float view_fresnel = 0.04f + 0.96f * one_minus_pow5(ndotv);
        float specular = distribution * geometry * fresnel /
                         fmaxf(4.0f * ndotv * ndotl, 1.0e-4f);
        result = vec3_scale(result, 1.0f - clearcoat * view_fresnel);
        result = v3_add(result, vec3_scale(radiance, specular * clearcoat * ndotl));
    }
    if (sheen > 0.001f && metallic < 0.999f) {
        float sheen_roughness = fmaxf(roughness, 0.35f);
        float inv_roughness = 1.0f / sheen_roughness;
        float sin2_half = fmaxf(0.0f, 1.0f - ndoth * ndoth);
        float distribution = (2.0f + inv_roughness) *
                             powf(sin2_half, 0.5f * inv_roughness) / (2.0f * M3D_PI);
        float visibility = 1.0f / fmaxf(4.0f * (ndotv + ndotl - ndotv * ndotl), 1.0e-4f);
        float strength = sheen * (1.0f - metallic) * distribution * visibility * ndotl * 0.5f;
        result = v3_add(result, v3_mul(vec3_scale(radiance, strength), albedo));
    }
    return result;
}

static M3D_Vec3 shade_pbr(M3D_Vec3 albedo,
                          M3D_Vec3 n,
                          M3D_Vec3 view,
                          M3D_Vec3 world,
                          float roughness,
                          float metallic,
                          float ao,
                          float clearcoat,
                          float sheen,
                          float shadow,
                          const M3D_Renderer *r) {
    M3D_Vec3 l = vec3_scale(r->light_direction, -1.0f), f0, out;
    float ndotv, hemi;
    uint32_t slot;
    view = vec3_normalize_or(view, (M3D_Vec3){0, 0, 1});
    n = vec3_normalize_or(n, (M3D_Vec3){0, 1, 0});
    roughness = clampf(roughness, .045f, 1.0f);
    metallic = clampf(metallic, 0, 1);
    ao = clampf(ao, 0, 1);
    f0 = v3_mix((M3D_Vec3){.04f, .04f, .04f}, albedo, metallic);
    out = pbr_layered_direct_light(
        albedo, n, view, l, (M3D_Vec3){r->light_intensity, r->light_intensity, r->light_intensity},
        roughness, metallic, clearcoat, sheen);
    out = vec3_scale(out, clampf(shadow, .25f, 1.0f));
    for (slot = 0; slot < M3D_MAX_POINT_LIGHTS; ++slot) {
        if (r->point_light_mask & (1u << slot)) {
            const M3D_PointLight *light = &r->point_lights[slot];
            M3D_Vec3 delta = m3d_vec3_sub(light->position, world);
            float distance = m3d_vec3_length(delta);
            if (distance > 0.0001f && distance < light->range) {
                float fade = 1.0f - distance / light->range;
                float attenuation = fade * fade / fmaxf(distance * distance, 0.01f);
                M3D_Vec3 radiance = vec3_scale(light->color, light->intensity * attenuation);
                M3D_Vec3 contribution = pbr_layered_direct_light(
                    albedo, n, view, vec3_scale(delta, 1.0f / distance), radiance,
                    roughness, metallic, clearcoat, sheen);
                out = v3_add(out, contribution);
            }
        }
    }
    ndotv = fmaxf(.001f, vec3_dot(n, view));
    hemi = r->ambient *
           (.62f + .38f * clampf(n.y * .5f + .5f, 0, 1)) * ao;
    out = v3_add(out, vec3_scale(albedo, hemi * (1.0f - metallic)));
    {
        M3D_Vec3 env = v3_mix((M3D_Vec3){.20f, .22f, .26f},
                              (M3D_Vec3){.58f, .62f, .70f},
                              clampf(n.y * .5f + .5f, 0, 1));
        float env_strength = r->ambient *
                             (.72f + .28f * (1.0f - roughness)) * ao;
        out = v3_add(out, vec3_scale(v3_mul(f0, env), env_strength));
    }
    if (clearcoat > 0.001f) {
        float coat_fresnel = 0.04f + 0.96f * one_minus_pow5(ndotv);
        M3D_Vec3 coat_environment = (M3D_Vec3){.58f, .62f, .70f};
        out = v3_add(out, vec3_scale(coat_environment,
                                     clearcoat * coat_fresnel * r->ambient * ao * .08f));
    }
    if (sheen > 0.001f)
        out = v3_add(out, vec3_scale(albedo, sheen * (1.0f - metallic) * r->ambient * ao * .025f));
    return out;
}
static M3D_Vec4 vec4_mul(M3D_Vec4 a, M3D_Vec4 b) {
    return (M3D_Vec4){a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w};
}
static void put_pixel_at(M3D_Renderer *r, size_t at, float z, uint32_t color) {
    M3D_Vec4 src, dst;
    float alpha;
    if (!finitef(z) || z < 0.0f || z > 1.0f)
        return;
    if (r->depth_test) {
        if (z >= r->depth[at])
            return;
        r->depth[at] = z;
    }
    if (r->blending) {
        src = unpack_color(color);
        alpha = src.w;
        if (alpha < 1.0f) {
            dst = unpack_color(r->pixels[at]);
            src.x = src.x * alpha + dst.x * (1.0f - alpha);
            src.y = src.y * alpha + dst.y * (1.0f - alpha);
            src.z = src.z * alpha + dst.z * (1.0f - alpha);
            src.w = alpha + dst.w * (1.0f - alpha);
            color = pack_color(src);
        }
    }
    r->pixels[at] = color;
    r->stats.pixels_written++;
}
static void raster_wire_line(M3D_Renderer *r,
                             const ScreenVertex *a,
                             const ScreenVertex *b,
                             uint32_t color) {
    double x0 = a->x, y0 = a->y, x1 = b->x, y1 = b->y;
    double dx = x1 - x0, dy = y1 - y0;
    double t0 = 0.0, t1 = 1.0;
    double p[4] = {-dx, dx, -dy, dy};
    double q[4] = {x0 - r->vx,
                   (double)r->vx + r->vw - 1.0 - x0,
                   y0 - r->vy,
                   (double)r->vy + r->vh - 1.0 - y0};
    int i, ix0, iy0, ix1, iy1, ddx, ddy, sx, sy, error, steps, step;
    float z0, z1;
    for (i = 0; i < 4; ++i) {
        if (fabs(p[i]) < 1.0e-12) {
            if (q[i] < 0.0)
                return;
        } else {
            double ratio = q[i] / p[i];
            if (p[i] < 0.0) {
                if (ratio > t1)
                    return;
                if (ratio > t0)
                    t0 = ratio;
            } else {
                if (ratio < t0)
                    return;
                if (ratio < t1)
                    t1 = ratio;
            }
        }
    }
    if (t1 < t0)
        return;
    ix0 = (int)lrint(x0 + t0 * dx);
    iy0 = (int)lrint(y0 + t0 * dy);
    ix1 = (int)lrint(x0 + t1 * dx);
    iy1 = (int)lrint(y0 + t1 * dy);
    z0 = a->z + (b->z - a->z) * (float)t0;
    z1 = a->z + (b->z - a->z) * (float)t1;
    ddx = abs(ix1 - ix0);
    ddy = abs(iy1 - iy0);
    steps = ddx > ddy ? ddx : ddy;
    sx = ix0 < ix1 ? 1 : -1;
    sy = iy0 < iy1 ? 1 : -1;
    error = ddx - ddy;
    for (step = 0; step <= steps; ++step) {
        int x = ix0, y = iy0;
        float t = steps ? (float)step / (float)steps : 0.0f;
        float z = z0 + (z1 - z0) * t;
        if (in_bounds(r, x, y) && x >= 0 && y >= 0 &&
            (uint32_t)x < r->width && (uint32_t)y < r->height)
            put_pixel_at(r, (size_t)(uint32_t)y * r->width + (uint32_t)x, z, color);
        if (step == steps)
            break;
        {
            int twice = error * 2;
            if (twice > -ddy) {
                error -= ddy;
                ix0 += sx;
            }
            if (twice < ddx) {
                error += ddx;
                iy0 += sy;
            }
        }
    }
}

static float clip_distance(const ScreenVertex *v, unsigned plane) {
    switch (plane) {
    case 0:
        return v->clip_x + v->clip_w;
    case 1:
        return v->clip_w - v->clip_x;
    case 2:
        return v->clip_y + v->clip_w;
    case 3:
        return v->clip_w - v->clip_y;
    case 4:
        return v->clip_z + v->clip_w;
    case 5:
        return v->clip_w - v->clip_z;
    default:
        return v->clip_w - 1.0e-6f;
    }
}
static ScreenVertex clip_interpolate(const ScreenVertex *a, const ScreenVertex *b, float t) {
    ScreenVertex v;
    v.clip_x = a->clip_x + (b->clip_x - a->clip_x) * t;
    v.clip_y = a->clip_y + (b->clip_y - a->clip_y) * t;
    v.clip_z = a->clip_z + (b->clip_z - a->clip_z) * t;
    v.clip_w = a->clip_w + (b->clip_w - a->clip_w) * t;
    v.u = a->u + (b->u - a->u) * t;
    v.v = a->v + (b->v - a->v) * t;
    v.normal = (M3D_Vec3){a->normal.x + (b->normal.x - a->normal.x) * t,
                          a->normal.y + (b->normal.y - a->normal.y) * t,
                          a->normal.z + (b->normal.z - a->normal.z) * t};
    v.world = (M3D_Vec3){a->world.x + (b->world.x - a->world.x) * t,
                         a->world.y + (b->world.y - a->world.y) * t,
                         a->world.z + (b->world.z - a->world.z) * t};
    v.color = (M3D_Vec4){a->color.x + (b->color.x - a->color.x) * t,
                         a->color.y + (b->color.y - a->color.y) * t,
                         a->color.z + (b->color.z - a->color.z) * t,
                         a->color.w + (b->color.w - a->color.w) * t};
    v.valid = 1;
    return v;
}
static unsigned clip_triangle_frustum(const ScreenVertex triangle[3], ScreenVertex output[16]) {
    ScreenVertex a[16], b[16];
    unsigned count = 3u, plane, i;
    memcpy(a, triangle, 3u * sizeof(*triangle));
    for (plane = 0; plane < 7u && count >= 3u; ++plane) {
        unsigned next_count = 0u;
        ScreenVertex previous = a[count - 1u];
        float previous_distance = clip_distance(&previous, plane);
        int previous_inside = previous_distance >= 0.0f;
        for (i = 0; i < count; ++i) {
            ScreenVertex current = a[i];
            float current_distance = clip_distance(&current, plane);
            int current_inside = current_distance >= 0.0f;
            if (previous_inside != current_inside) {
                float denominator = previous_distance - current_distance;
                if (fabsf(denominator) > 1.0e-20f && next_count < 16u) {
                    float t = previous_distance / denominator;
                    b[next_count++] = clip_interpolate(&previous, &current, clamp01(t));
                }
            }
            if (current_inside && next_count < 16u)
                b[next_count++] = current;
            previous = current;
            previous_distance = current_distance;
            previous_inside = current_inside;
        }
        count = next_count;
        memcpy(a, b, count * sizeof(*a));
    }
    if (count >= 3u)
        memcpy(output, a, count * sizeof(*output));
    return count;
}
static int clip_to_screen(const M3D_Renderer *r, ScreenVertex *v) {
    float inv_w;
    if (!finitef(v->clip_w) || v->clip_w <= 1.0e-6f)
        return 0;
    inv_w = 1.0f / v->clip_w;
    v->inv_w = inv_w;
    v->x = (v->clip_x * inv_w * .5f + .5f) * (float)r->vw + (float)r->vx;
    v->y = (1.0f - (v->clip_y * inv_w * .5f + .5f)) * (float)r->vh + (float)r->vy;
    v->z = v->clip_z * inv_w * .5f + .5f;
    return finitef(v->x) && finitef(v->y) && finitef(v->z);
}
static void raster_triangle(M3D_Renderer *r,
                            ScreenVertex a,
                            ScreenVertex b,
                            ScreenVertex c,
                            const M3D_Material *mat,
                            const M3D_Camera *cam) {
    float area = edge(a.x, a.y, b.x, b.y, c.x, c.y), inv_area;
    float minxf, maxxf, minyf, maxyf, left, right, top, bottom;
    float detuv, dudx = 0.0f, dudy = 0.0f, dvdx = 0.0f, dvdy = 0.0f;
    float e0_row, e1_row, e2_row, e0_dx, e1_dx, e2_dx, e0_dy, e1_dy, e2_dy;
    int minx, maxx, miny, maxy, x, y;
    M3D_Vec4 base = mat->base_color;
    float opacity = clamp01(mat->opacity);
    M3D_Vec3 tangent = {1, 0, 0};
    float tangent_sign = 1.0f;
    TextureSampler diffuse_sampler, orm_sampler, normal_sampler;
    if (!finitef(area) || fabsf(area) < 0.00001f) {
        r->stats.triangles_culled++;
        return;
    }
    if (r->culling && area > 0.0f) {
        r->stats.triangles_culled++;
        return;
    }
    minxf = fminf(a.x, fminf(b.x, c.x));
    maxxf = fmaxf(a.x, fmaxf(b.x, c.x));
    minyf = fminf(a.y, fminf(b.y, c.y));
    maxyf = fmaxf(a.y, fmaxf(b.y, c.y));
    left = (float)r->vx;
    top = (float)r->vy;
    right = (float)(r->vx + (int)r->vw - 1);
    bottom = (float)(r->vy + (int)r->vh - 1);
    if (maxxf < left || minxf > right || maxyf < top || minyf > bottom) {
        r->stats.triangles_culled++;
        return;
    }
    minxf = fmaxf(minxf, left);
    minyf = fmaxf(minyf, top);
    maxxf = fminf(maxxf, right);
    maxyf = fminf(maxyf, bottom);
    minx = (int)floorf(minxf);
    maxx = (int)ceilf(maxxf);
    miny = (int)floorf(minyf);
    maxy = (int)ceilf(maxyf);
    if (minx > maxx || miny > maxy) {
        r->stats.triangles_culled++;
        return;
    }
    inv_area = 1.0f / area;
    detuv = (b.u - a.u) * (c.v - a.v) - (c.u - a.u) * (b.v - a.v);
    if (fabsf(detuv) > 1.0e-8f) {
        M3D_Vec3 e1 = m3d_vec3_sub(b.world, a.world);
        M3D_Vec3 e2 = m3d_vec3_sub(c.world, a.world);
        float inv_detuv = 1.0f / detuv;
        M3D_Vec3 t = {
            (e1.x * (c.v - a.v) - e2.x * (b.v - a.v)) * inv_detuv,
            (e1.y * (c.v - a.v) - e2.y * (b.v - a.v)) * inv_detuv,
            (e1.z * (c.v - a.v) - e2.z * (b.v - a.v)) * inv_detuv};
        M3D_Vec3 bitangent = {
            (e2.x * (b.u - a.u) - e1.x * (c.u - a.u)) * inv_detuv,
            (e2.y * (b.u - a.u) - e1.y * (c.u - a.u)) * inv_detuv,
            (e2.z * (b.u - a.u) - e1.z * (c.u - a.u)) * inv_detuv};
        M3D_Vec3 face_normal = vec3_normalize_or(m3d_vec3_cross(e1, e2), (M3D_Vec3){0, 1, 0});
        tangent = vec3_normalize_or(t, tangent);
        tangent_sign = vec3_dot(m3d_vec3_cross(face_normal, tangent), bitangent) < 0.0f ? -1.0f : 1.0f;
    }
    if (fabsf(area) > M3D_EPSILON) {
        float dx1 = b.x - a.x, dy1 = b.y - a.y, dx2 = c.x - a.x, dy2 = c.y - a.y;
        dudx = ((b.u - a.u) * dy2 - (c.u - a.u) * dy1) * inv_area;
        dudy = (dx1 * (c.u - a.u) - dx2 * (b.u - a.u)) * inv_area;
        dvdx = ((b.v - a.v) * dy2 - (c.v - a.v) * dy1) * inv_area;
        dvdy = (dx1 * (c.v - a.v) - dx2 * (b.v - a.v)) * inv_area;
    }
    diffuse_sampler = texture_sampler_create(r, mat->diffuse_map, dudx, dudy, dvdx, dvdy);
    orm_sampler = texture_sampler_create(r, mat->orm_map, dudx, dudy, dvdx, dvdy);
    normal_sampler = texture_sampler_create(r, mat->normal_map, dudx, dudy, dvdx, dvdy);
    if (r->wireframe) {
        const uint32_t wire_color = M3D_COLOR_RGB(245, 245, 245);
        raster_wire_line(r, &a, &b, wire_color);
        raster_wire_line(r, &b, &c, wire_color);
        raster_wire_line(r, &c, &a, wire_color);
        r->stats.triangles_drawn++;
        return;
    }
    e0_dx = (b.y - c.y) * inv_area;
    e0_dy = (c.x - b.x) * inv_area;
    e1_dx = (c.y - a.y) * inv_area;
    e1_dy = (a.x - c.x) * inv_area;
    e2_dx = (a.y - b.y) * inv_area;
    e2_dy = (b.x - a.x) * inv_area;
    e0_row = edge(b.x, b.y, c.x, c.y, (float)minx + 0.5f, (float)miny + 0.5f) * inv_area;
    e1_row = edge(c.x, c.y, a.x, a.y, (float)minx + 0.5f, (float)miny + 0.5f) * inv_area;
    e2_row = 1.0f - e0_row - e1_row;
    for (y = miny; y <= maxy; y++) {
        float e0 = e0_row, e1 = e1_row, e2 = e2_row;
        size_t row = (size_t)(uint32_t)y * r->width;
        for (x = minx; x <= maxx; x++) {
            float w0 = e0, w1 = e1, w2 = e2;
            if (w0 >= -1.0e-6f && w1 >= -1.0e-6f && w2 >= -1.0e-6f) {
                float z = w0 * a.z + w1 * b.z + w2 * c.z;
                float denom = w0 * a.inv_w + w1 * b.inv_w + w2 * c.inv_w;
                if (denom > M3D_EPSILON && finitef(denom)) {
                    float inv_denom = 1.0f / denom;
                    float u =
                        (w0 * a.u * a.inv_w + w1 * b.u * b.inv_w + w2 * c.u * c.inv_w) * inv_denom;
                    float v =
                        (w0 * a.v * a.inv_w + w1 * b.v * b.inv_w + w2 * c.v * c.inv_w) * inv_denom;
                    M3D_Vec3 n = {(w0 * a.normal.x * a.inv_w + w1 * b.normal.x * b.inv_w +
                                   w2 * c.normal.x * c.inv_w) *
                                      inv_denom,
                                  (w0 * a.normal.y * a.inv_w + w1 * b.normal.y * b.inv_w +
                                   w2 * c.normal.y * c.inv_w) *
                                      inv_denom,
                                  (w0 * a.normal.z * a.inv_w + w1 * b.normal.z * b.inv_w +
                                   w2 * c.normal.z * c.inv_w) *
                                      inv_denom};
                    M3D_Vec3 world = {(w0 * a.world.x * a.inv_w + w1 * b.world.x * b.inv_w +
                                       w2 * c.world.x * c.inv_w) *
                                          inv_denom,
                                      (w0 * a.world.y * a.inv_w + w1 * b.world.y * b.inv_w +
                                       w2 * c.world.y * c.inv_w) *
                                          inv_denom,
                                      (w0 * a.world.z * a.inv_w + w1 * b.world.z * b.inv_w +
                                       w2 * c.world.z * c.inv_w) *
                                          inv_denom};
                    M3D_Vec4 vc = {(w0 * a.color.x * a.inv_w + w1 * b.color.x * b.inv_w +
                                    w2 * c.color.x * c.inv_w) *
                                       inv_denom,
                                   (w0 * a.color.y * a.inv_w + w1 * b.color.y * b.inv_w +
                                    w2 * c.color.y * c.inv_w) *
                                       inv_denom,
                                   (w0 * a.color.z * a.inv_w + w1 * b.color.z * b.inv_w +
                                    w2 * c.color.z * c.inv_w) *
                                       inv_denom,
                                   (w0 * a.color.w * a.inv_w + w1 * b.color.w * b.inv_w +
                                    w2 * c.color.w * c.inv_w) *
                                       inv_denom};
                    M3D_Vec4 tex = texture_sampler_sample(&diffuse_sampler, u, v);
                    M3D_Vec4 col = vec4_mul(vec4_mul(base, vc), tex);
                    col.w *= opacity;
                    if (r->shading == M3D_SHADE_LAMBERT) {
                        float directional;
                        M3D_Vec3 lit;
                        uint32_t slot;
                        n = vec3_normalize_or(n, (M3D_Vec3){0, 1, 0});
                        directional = r->light_intensity *
                                      fmaxf(0.0f, vec3_dot(n, vec3_scale(r->light_direction, -1.0f))) *
                                      shadow_visibility(r, world);
                        lit = (M3D_Vec3){col.x * (r->ambient + directional),
                                         col.y * (r->ambient + directional),
                                         col.z * (r->ambient + directional)};
                        for (slot = 0; slot < M3D_MAX_POINT_LIGHTS; ++slot) {
                            if (r->point_light_mask & (1u << slot)) {
                                const M3D_PointLight *light = &r->point_lights[slot];
                                M3D_Vec3 delta = m3d_vec3_sub(light->position, world);
                                float distance = m3d_vec3_length(delta);
                                if (distance > 0.0001f && distance < light->range) {
                                    float ndotl = fmaxf(0.0f, vec3_dot(n, vec3_scale(delta, 1.0f / distance)));
                                    float fade = 1.0f - distance / light->range;
                                    float factor = light->intensity * ndotl * fade * fade /
                                                   fmaxf(distance * distance, 0.01f);
                                    lit.x += col.x * light->color.x * factor;
                                    lit.y += col.y * light->color.y * factor;
                                    lit.z += col.z * light->color.z * factor;
                                }
                            }
                        }
                        col.x = lit.x + mat->emissive * mat->emissive_color.x;
                        col.y = lit.y + mat->emissive * mat->emissive_color.y;
                        col.z = lit.z + mat->emissive * mat->emissive_color.z;
                    } else if (r->shading == M3D_SHADE_PBR) {
                        M3D_Vec3 albedo = {
                            srgb_to_linear(col.x), srgb_to_linear(col.y), srgb_to_linear(col.z)};
                        M3D_Vec4 orm = texture_sampler_sample(&orm_sampler, u, v);
                        float rough = clampf(mat->roughness * orm.y, .045f, 1.0f);
                        float metal = clampf(mat->metallic * orm.z, 0.0f, 1.0f);
                        float ao = clampf(orm.x, 0.0f, 1.0f);
                        n = vec3_normalize_or(n, (M3D_Vec3){0, 1, 0});
                        if (mat->normal_map) {
                            M3D_Vec4 nm = texture_sampler_sample(&normal_sampler, u, v);
                            M3D_Vec3 tn = vec3_normalize_or((M3D_Vec3){nm.x * 2.0f - 1.0f,
                                                                       nm.y * 2.0f - 1.0f,
                                                                       nm.z * 2.0f - 1.0f},
                                                            (M3D_Vec3){0, 0, 1});
                            M3D_Vec3 t = vec3_normalize_or(
                                m3d_vec3_sub(tangent, vec3_scale(n, vec3_dot(n, tangent))),
                                (M3D_Vec3){1, 0, 0});
                            M3D_Vec3 bit = vec3_scale(
                                vec3_normalize_or(m3d_vec3_cross(n, t), (M3D_Vec3){0, 0, 1}),
                                tangent_sign);
                            n = vec3_normalize_or(
                                v3_add(v3_add(vec3_scale(t, tn.x), vec3_scale(bit, tn.y)),
                                       vec3_scale(n, tn.z)),
                                n);
                        }
                        {
                            M3D_Vec3 viewvec = m3d_vec3_sub(cam->position, world);
                            float shadow = shadow_visibility(r, world);
                            M3D_Vec3 lit = shade_pbr(albedo,
                                                     n,
                                                     viewvec,
                                                     world,
                                                     rough,
                                                     metal,
                                                     ao,
                                                     mat->clearcoat,
                                                     mat->sheen,
                                                     shadow,
                                                     r);
                            col.x = linear_to_srgb(
                                aces_filmic(lit.x + mat->emissive * mat->emissive_color.x));
                            col.y = linear_to_srgb(
                                aces_filmic(lit.y + mat->emissive * mat->emissive_color.y));
                            col.z = linear_to_srgb(
                                aces_filmic(lit.z + mat->emissive * mat->emissive_color.z));
                        }
                    } else {
                        col.x += mat->emissive * mat->emissive_color.x;
                        col.y += mat->emissive * mat->emissive_color.y;
                        col.z += mat->emissive * mat->emissive_color.z;
                    }
                    put_pixel_at(r, row + (uint32_t)x, z, pack_color(col));
                }
            }
            e0 += e0_dx;
            e1 += e1_dx;
            e2 += e2_dx;
        }
        e0_row += e0_dy;
        e1_row += e1_dy;
        e2_row += e2_dy;
    }
    r->stats.triangles_drawn++;
}
M3D_Status m3d_renderer_draw_mesh(M3D_Renderer *r,
                                  const M3D_Mesh *mesh,
                                  const M3D_Transform *t,
                                  const M3D_Camera *cam,
                                  const M3D_Material *mat) {
    const M3D_Vertex *verts;
    const uint32_t *indices;
    M3D_MeshInfo info;
    M3D_Material def;
    M3D_Mat4 model, vp, mvp;
    NormalTransform normal_transform;
    M3D_Status st;
    uint32_t i;
    if (!r || !mesh || !t || !cam)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "draw_mesh: renderer, mesh, transform and camera are required");
    if (!r->in_frame)
        return gfx_error(M3D_ERROR_INVALID_STATE, "draw_mesh: call begin_frame before drawing");
    if (!finitef(t->position.x) || !finitef(t->position.y) || !finitef(t->position.z) ||
        !finitef(t->rotation.x) || !finitef(t->rotation.y) || !finitef(t->rotation.z) ||
        !finitef(t->scale.x) || !finitef(t->scale.y) || !finitef(t->scale.z) ||
        fabsf(t->scale.x) < M3D_EPSILON || fabsf(t->scale.y) < M3D_EPSILON ||
        fabsf(t->scale.z) < M3D_EPSILON)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "draw_mesh: transform contains non-finite values or zero scale");
    if (!mat) {
        m3d_material_init(&def);
        mat = &def;
    }
    if (!finitef(mat->base_color.x) || !finitef(mat->base_color.y) || !finitef(mat->base_color.z) ||
        !finitef(mat->base_color.w) || !finitef(mat->opacity) || mat->opacity < 0 ||
        mat->opacity > 1 || !finitef(mat->emissive) || mat->emissive < 0 ||
        !finitef(mat->roughness) || mat->roughness < 0 || mat->roughness > 1 ||
        !finitef(mat->metallic) || mat->metallic < 0 || mat->metallic > 1 ||
        !finitef(mat->emissive_color.x) || !finitef(mat->emissive_color.y) ||
        !finitef(mat->emissive_color.z) || mat->emissive_color.x < 0 || mat->emissive_color.y < 0 ||
        mat->emissive_color.z < 0 || !finitef(mat->clearcoat) || mat->clearcoat < 0 ||
        mat->clearcoat > 1 || !finitef(mat->sheen) || mat->sheen < 0 || mat->sheen > 1)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "draw_mesh: material fields are outside their valid ranges");
    if (!matrix_finite(cam->view) || !matrix_finite(cam->projection))
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "draw_mesh: camera matrices contain NaN or infinity");
    if (m3d_mesh_get_info(mesh, &info) != M3D_OK ||
        m3d_mesh_get_data(mesh, &verts, &indices) != M3D_OK)
        return M3D_ERROR_INVALID_STATE;
    st = reserve_array((void **)&r->vertex_cache,
                       &r->vertex_cache_capacity,
                       info.vertex_count,
                       sizeof(*r->vertex_cache),
                       "draw_mesh: transformed vertex cache allocation failed");
    if (st != M3D_OK)
        return st;
    model = m3d_transform_matrix(t);
    vp = m3d_camera_view_projection(cam);
    mvp = m3d_mat4_multiply(vp, model);
    normal_transform = normal_transform_create(t);
    for (i = 0; i < info.vertex_count; i++) {
        const M3D_Vertex *v = &verts[i];
        M3D_Vec4 clip =
            mat4_mul_v4(mvp, (M3D_Vec4){v->position.x, v->position.y, v->position.z, 1.0f});
        ScreenVertex *sv = &r->vertex_cache[i];
        sv->valid = 0;
        if (!finitef(clip.x) || !finitef(clip.y) || !finitef(clip.z) || !finitef(clip.w))
            continue;
        sv->clip_x = clip.x;
        sv->clip_y = clip.y;
        sv->clip_z = clip.z;
        sv->clip_w = clip.w;
        sv->u = v->uv.x;
        sv->v = v->uv.y;
        sv->normal = transform_normal(v->normal, &normal_transform);
        {
            M3D_Vec4 world =
                mat4_mul_v4(model, (M3D_Vec4){v->position.x, v->position.y, v->position.z, 1.0f});
            sv->world = (M3D_Vec3){world.x, world.y, world.z};
        }
        sv->color = v->color;
        sv->valid = 1;
    }
    r->stats.draw_calls++;
    for (i = 0; i < info.index_count; i += 3u) {
        ScreenVertex source[3], clipped[16];
        unsigned clipped_count, fan;
        uint32_t ia = indices[i], ib = indices[i + 1u], ic = indices[i + 2u];
        r->stats.triangles_submitted++;
        source[0] = r->vertex_cache[ia];
        source[1] = r->vertex_cache[ib];
        source[2] = r->vertex_cache[ic];
        if (!source[0].valid || !source[1].valid || !source[2].valid) {
            r->stats.triangles_culled++;
            continue;
        }
        clipped_count = clip_triangle_frustum(source, clipped);
        if (clipped_count < 3u) {
            r->stats.triangles_culled++;
            continue;
        }
        for (fan = 1u; fan + 1u < clipped_count; ++fan) {
            ScreenVertex a = clipped[0];
            ScreenVertex b = clipped[fan];
            ScreenVertex c = clipped[fan + 1u];
            if (!clip_to_screen(r, &a) || !clip_to_screen(r, &b) || !clip_to_screen(r, &c)) {
                r->stats.triangles_culled++;
                continue;
            }
            raster_triangle(r, a, b, c, mat, cam);
        }
    }
    return M3D_OK;
}
M3D_Status m3d_renderer_draw_scene(M3D_Renderer *r, const M3D_Scene *s, const M3D_Camera *cam) {
    uint32_t i;
    if (!r || !s || !cam)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "draw_scene: renderer, scene and camera are required");
    if (!r->in_frame)
        return gfx_error(M3D_ERROR_INVALID_STATE, "draw_scene: call begin_frame before drawing");
    for (i = 0; i < m3d_scene_count(s); i++) {
        M3D_SceneObjectInfo info;
        if (m3d_scene_get_object(s, i, &info) != M3D_OK)
            return M3D_ERROR_INVALID_STATE;
        if (info.visible) {
            M3D_Status st =
                m3d_renderer_draw_mesh(r, info.mesh, &info.transform, cam, &info.material);
            if (st != M3D_OK)
                return st;
        }
    }
    return M3D_OK;
}
M3D_Status
m3d_renderer_draw_line_2d(M3D_Renderer *r, int x0, int y0, int x1, int y1, uint32_t color) {
    double ax, ay, bx, by, dx, dy, t0 = 0.0, t1 = 1.0, p[4], q[4];
    int i;
    int ix0, iy0, ix1, iy1, ddx, sx, ddy, sy, err;
    if (!r || !r->in_frame)
        return gfx_error(M3D_ERROR_INVALID_STATE, "draw_line_2d: active renderer frame required");
    ax = (double)x0;
    ay = (double)y0;
    bx = (double)x1;
    by = (double)y1;
    dx = bx - ax;
    dy = by - ay;
    p[0] = -dx;
    p[1] = dx;
    p[2] = -dy;
    p[3] = dy;
    q[0] = ax - (double)r->vx;
    q[1] = (double)(r->vx + (int)r->vw - 1) - ax;
    q[2] = ay - (double)r->vy;
    q[3] = (double)(r->vy + (int)r->vh - 1) - ay;
    for (i = 0; i < 4; i++) {
        if (fabs(p[i]) < 1.0e-12) {
            if (q[i] < 0.0)
                return M3D_OK;
        } else {
            double ratio = q[i] / p[i];
            if (p[i] < 0.0) {
                if (ratio > t1)
                    return M3D_OK;
                if (ratio > t0)
                    t0 = ratio;
            } else {
                if (ratio < t0)
                    return M3D_OK;
                if (ratio < t1)
                    t1 = ratio;
            }
        }
    }
    if (t1 < t0)
        return M3D_OK;
    ix0 = (int)lrint(ax + t0 * dx);
    iy0 = (int)lrint(ay + t0 * dy);
    ix1 = (int)lrint(ax + t1 * dx);
    iy1 = (int)lrint(ay + t1 * dy);
    ddx = abs(ix1 - ix0);
    sx = ix0 < ix1 ? 1 : -1;
    ddy = -abs(iy1 - iy0);
    sy = iy0 < iy1 ? 1 : -1;
    err = ddx + ddy;
    for (;;) {
        put_overlay_pixel(r, ix0, iy0, color);
        if (ix0 == ix1 && iy0 == iy1)
            break;
        {
            int e2 = 2 * err;
            if (e2 >= ddy) {
                err += ddy;
                ix0 += sx;
            }
            if (e2 <= ddx) {
                err += ddx;
                iy0 += sy;
            }
        }
    }
    return M3D_OK;
}
static const uint8_t m3d_font_5x7[128][5] = {
    ['A'] = {0x7e, 0x11, 0x11, 0x11, 0x7e}, ['B'] = {0x7f, 0x49, 0x49, 0x49, 0x36},
    ['C'] = {0x3e, 0x41, 0x41, 0x41, 0x22}, ['D'] = {0x7f, 0x41, 0x41, 0x22, 0x1c},
    ['E'] = {0x7f, 0x49, 0x49, 0x49, 0x41}, ['F'] = {0x7f, 0x09, 0x09, 0x09, 0x01},
    ['G'] = {0x3e, 0x41, 0x49, 0x49, 0x7a}, ['H'] = {0x7f, 0x08, 0x08, 0x08, 0x7f},
    ['I'] = {0x00, 0x41, 0x7f, 0x41, 0x00}, ['J'] = {0x20, 0x40, 0x41, 0x3f, 0x01},
    ['K'] = {0x7f, 0x08, 0x14, 0x22, 0x41}, ['L'] = {0x7f, 0x40, 0x40, 0x40, 0x40},
    ['M'] = {0x7f, 0x02, 0x0c, 0x02, 0x7f}, ['N'] = {0x7f, 0x04, 0x08, 0x10, 0x7f},
    ['O'] = {0x3e, 0x41, 0x41, 0x41, 0x3e}, ['P'] = {0x7f, 0x09, 0x09, 0x09, 0x06},
    ['Q'] = {0x3e, 0x41, 0x51, 0x21, 0x5e}, ['R'] = {0x7f, 0x09, 0x19, 0x29, 0x46},
    ['S'] = {0x46, 0x49, 0x49, 0x49, 0x31}, ['T'] = {0x01, 0x01, 0x7f, 0x01, 0x01},
    ['U'] = {0x3f, 0x40, 0x40, 0x40, 0x3f}, ['V'] = {0x1f, 0x20, 0x40, 0x20, 0x1f},
    ['W'] = {0x3f, 0x40, 0x30, 0x40, 0x3f}, ['X'] = {0x63, 0x14, 0x08, 0x14, 0x63},
    ['Y'] = {0x07, 0x08, 0x70, 0x08, 0x07}, ['Z'] = {0x61, 0x51, 0x49, 0x45, 0x43},
    ['0'] = {0x3e, 0x51, 0x49, 0x45, 0x3e}, ['1'] = {0x00, 0x42, 0x7f, 0x40, 0x00},
    ['2'] = {0x62, 0x51, 0x49, 0x49, 0x46}, ['3'] = {0x22, 0x41, 0x49, 0x49, 0x36},
    ['4'] = {0x18, 0x14, 0x12, 0x7f, 0x10}, ['5'] = {0x2f, 0x49, 0x49, 0x49, 0x31},
    ['6'] = {0x3e, 0x49, 0x49, 0x49, 0x32}, ['7'] = {0x01, 0x71, 0x09, 0x05, 0x03},
    ['8'] = {0x36, 0x49, 0x49, 0x49, 0x36}, ['9'] = {0x26, 0x49, 0x49, 0x49, 0x3e},
    ['.'] = {0x00, 0x60, 0x60, 0x00, 0x00}, [','] = {0x00, 0x40, 0x20, 0x00, 0x00},
    [':'] = {0x00, 0x36, 0x36, 0x00, 0x00}, [';'] = {0x00, 0x56, 0x36, 0x00, 0x00},
    ['-'] = {0x08, 0x08, 0x08, 0x08, 0x08}, ['_'] = {0x40, 0x40, 0x40, 0x40, 0x40},
    ['+'] = {0x08, 0x08, 0x3e, 0x08, 0x08}, ['/'] = {0x60, 0x18, 0x06, 0x01, 0x00},
    ['\\'] = {0x01, 0x06, 0x18, 0x60, 0x00}, ['('] = {0x00, 0x1c, 0x22, 0x41, 0x00},
    [')'] = {0x00, 0x41, 0x22, 0x1c, 0x00}, ['['] = {0x00, 0x7f, 0x41, 0x41, 0x00},
    [']'] = {0x00, 0x41, 0x41, 0x7f, 0x00}, ['='] = {0x14, 0x14, 0x14, 0x14, 0x14},
    ['!'] = {0x00, 0x00, 0x5f, 0x00, 0x00}, ['?'] = {0x02, 0x01, 0x51, 0x09, 0x06},
    ['#'] = {0x14, 0x7f, 0x14, 0x7f, 0x14}, ['%'] = {0x63, 0x13, 0x08, 0x64, 0x63},
    ['*'] = {0x14, 0x08, 0x3e, 0x08, 0x14}, ['<'] = {0x08, 0x14, 0x22, 0x41, 0x00},
    ['>'] = {0x00, 0x41, 0x22, 0x14, 0x08}, ['"'] = {0x03, 0x00, 0x03, 0x00, 0x00},
    ['\''] = {0x00, 0x03, 0x00, 0x00, 0x00}, ['|'] = {0x00, 0x00, 0x7f, 0x00, 0x00},
    [' '] = {0, 0, 0, 0, 0}
};

M3D_Status m3d_renderer_draw_rect_2d(M3D_Renderer *r,
                                     int x,
                                     int y,
                                     uint32_t width,
                                     uint32_t height,
                                     uint32_t color,
                                     int filled) {
    if (!r || !r->in_frame || !valid_bool(filled) || width == 0u || height == 0u)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "draw_rect_2d: active frame, positive size and filled flag 0 or 1 required");
    if (width > M3D_MAX_DIMENSION || height > M3D_MAX_DIMENSION)
        return gfx_error(M3D_ERROR_OUT_OF_RANGE, "draw_rect_2d: dimensions exceed the draw limit");
    if (filled) {
        int64_t left = x;
        int64_t right = (int64_t)x + width - 1;
        int64_t top = y;
        int64_t bottom = (int64_t)y + height - 1;
        int64_t min_x = r->vx;
        int64_t max_x = (int64_t)r->vx + r->vw - 1;
        int64_t min_y = r->vy;
        int64_t max_y = (int64_t)r->vy + r->vh - 1;
        int64_t py;
        if (min_x < 0) min_x = 0;
        if (min_y < 0) min_y = 0;
        if (max_x >= (int64_t)r->width) max_x = (int64_t)r->width - 1;
        if (max_y >= (int64_t)r->height) max_y = (int64_t)r->height - 1;
        if (left < min_x) left = min_x;
        if (right > max_x) right = max_x;
        if (top < min_y) top = min_y;
        if (bottom > max_y) bottom = max_y;
        for (py = top; py <= bottom; ++py)
            put_overlay_span(r, left, right, py, color);
        return M3D_OK;
    }
    {
        int64_t right64 = (int64_t)x + (int64_t)width - 1;
        int64_t bottom64 = (int64_t)y + (int64_t)height - 1;
        int right = right64 > INT_MAX ? INT_MAX : (right64 < INT_MIN ? INT_MIN : (int)right64);
        int bottom = bottom64 > INT_MAX ? INT_MAX : (bottom64 < INT_MIN ? INT_MIN : (int)bottom64);
        if (m3d_renderer_draw_line_2d(r, x, y, right, y, color) != M3D_OK ||
            m3d_renderer_draw_line_2d(r, x, bottom, right, bottom, color) != M3D_OK ||
            m3d_renderer_draw_line_2d(r, x, y, x, bottom, color) != M3D_OK ||
            m3d_renderer_draw_line_2d(r, right, y, right, bottom, color) != M3D_OK)
            return M3D_ERROR_INVALID_STATE;
    }
    return M3D_OK;
}

M3D_Status m3d_renderer_draw_circle_2d(M3D_Renderer *r,
                                       int center_x,
                                       int center_y,
                                       uint32_t radius,
                                       uint32_t color,
                                       int filled) {
    int64_t x, y, decision;
    if (!r || !r->in_frame || !valid_bool(filled) || radius == 0u)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "draw_circle_2d: active frame, positive radius and filled flag 0 or 1 required");
    if (radius > M3D_MAX_DIMENSION)
        return gfx_error(M3D_ERROR_OUT_OF_RANGE, "draw_circle_2d: radius exceeds the draw limit");
    x = radius;
    y = 0;
    decision = 1 - (int64_t)radius;
    while (x >= y) {
        if (filled) {
            int64_t left = (int64_t)center_x - x;
            int64_t right = (int64_t)center_x + x;
            int64_t top = (int64_t)center_y - y;
            int64_t bottom = (int64_t)center_y + y;
            int64_t left2 = (int64_t)center_x - y;
            int64_t right2 = (int64_t)center_x + y;
            int64_t top2 = (int64_t)center_y - x;
            int64_t bottom2 = (int64_t)center_y + x;
            put_overlay_span(r, left, right, top, color);
            put_overlay_span(r, left, right, bottom, color);
            put_overlay_span(r, left2, right2, top2, color);
            put_overlay_span(r, left2, right2, bottom2, color);
        } else {
            int64_t points[8][2] = {
                {(int64_t)center_x + x, (int64_t)center_y + y},
                {(int64_t)center_x + y, (int64_t)center_y + x},
                {(int64_t)center_x - y, (int64_t)center_y + x},
                {(int64_t)center_x - x, (int64_t)center_y + y},
                {(int64_t)center_x - x, (int64_t)center_y - y},
                {(int64_t)center_x - y, (int64_t)center_y - x},
                {(int64_t)center_x + y, (int64_t)center_y - x},
                {(int64_t)center_x + x, (int64_t)center_y - y}};
            unsigned i;
            for (i = 0; i < 8u; ++i)
                if (points[i][0] >= INT_MIN && points[i][0] <= INT_MAX &&
                    points[i][1] >= INT_MIN && points[i][1] <= INT_MAX)
                    put_overlay_pixel(r, (int)points[i][0], (int)points[i][1], color);
        }
        ++y;
        if (decision <= 0)
            decision += 2 * y + 1;
        else {
            --x;
            decision += 2 * (y - x) + 1;
        }
    }
    return M3D_OK;
}

M3D_Status m3d_renderer_draw_text(M3D_Renderer *r,
                                  int x,
                                  int y,
                                  const char *text,
                                  uint32_t color,
                                  uint32_t scale) {
    int64_t pen_x = x, pen_y = y;
    size_t length = 0, i;
    if (!r || !r->in_frame || !text || scale == 0u || scale > 16u)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "draw_text: active frame, text and scale in [1,16] required");
    while (text[length]) {
        if (++length > 4096u)
            return gfx_error(M3D_ERROR_OUT_OF_RANGE, "draw_text: string exceeds 4096 bytes");
    }
    for (i = 0; i < length; ++i) {
        unsigned char ch = (unsigned char)text[i];
        unsigned column, row;
        if (ch == '\n') {
            pen_x = x;
            pen_y += (int64_t)8u * scale;
            continue;
        }
        if (ch == '\r')
            continue;
        if (ch == '\t') {
            pen_x += (int64_t)24u * scale;
            continue;
        }
        if (ch < 128u)
            ch = (unsigned char)toupper(ch);
        else
            ch = '?';
        for (column = 0; column < 5u; ++column)
            for (row = 0; row < 7u; ++row)
                if (m3d_font_5x7[ch][column] & (1u << row)) {
                    uint32_t sx, sy;
                    for (sy = 0; sy < scale; ++sy)
                        for (sx = 0; sx < scale; ++sx) {
                            int64_t px = pen_x + (int64_t)(column * scale + sx);
                            int64_t py = pen_y + (int64_t)(row * scale + sy);
                            if (px >= INT_MIN && px <= INT_MAX && py >= INT_MIN && py <= INT_MAX)
                                put_overlay_pixel(r, (int)px, (int)py, color);
                        }
                }
        pen_x += (int64_t)6u * scale;
    }
    return M3D_OK;
}

M3D_Status
m3d_renderer_get_pixels(const M3D_Renderer *r, const uint32_t **p, uint32_t *w, uint32_t *h) {
    if (!r || !p || !w || !h)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "get_pixels: renderer and all output pointers are required");
    *p = r->pixels;
    *w = r->width;
    *h = r->height;
    return M3D_OK;
}
M3D_Status m3d_renderer_get_stats(const M3D_Renderer *r, M3D_RendererStats *s) {
    if (!r || !s)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "get_stats: renderer and output pointer are required");
    *s = r->stats;
    return M3D_OK;
}
static int write_u16(FILE *f, uint16_t v) {
    return fputc((int)(v & 255u), f) != EOF && fputc((int)((v >> 8) & 255u), f) != EOF;
}
static int write_u32(FILE *f, uint32_t v) {
    return fputc((int)(v & 255u), f) != EOF && fputc((int)((v >> 8) & 255u), f) != EOF &&
           fputc((int)((v >> 16) & 255u), f) != EOF && fputc((int)((v >> 24) & 255u), f) != EOF;
}
M3D_Status m3d_renderer_save_bmp(const M3D_Renderer *r, const char *path) {
    FILE *f;
    uint32_t y, x, pad, rowbytes, file_size;
    if (!r || !path || !path[0])
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "save_bmp: renderer and non-empty path are required");
    rowbytes = r->width * 3u;
    pad = (4u - (rowbytes % 4u)) % 4u;
    if ((uint64_t)54 + (uint64_t)(rowbytes + pad) * r->height > UINT32_MAX)
        return gfx_error(M3D_ERROR_OUT_OF_RANGE,
                         "save_bmp: output image exceeds BMP file size limit");
    file_size = 54u + (rowbytes + pad) * r->height;
    f = fopen(path, "wb");
    if (!f)
        return gfx_error(M3D_ERROR_IO, "save_bmp: could not open output file");
    if (fputc('B', f) == EOF || fputc('M', f) == EOF || !write_u32(f, file_size) ||
        !write_u32(f, 0) || !write_u32(f, 54) || !write_u32(f, 40) || !write_u32(f, r->width) ||
        !write_u32(f, r->height) || !write_u16(f, 1) || !write_u16(f, 24) || !write_u32(f, 0) ||
        !write_u32(f, rowbytes * r->height) || !write_u32(f, 2835) || !write_u32(f, 2835) ||
        !write_u32(f, 0) || !write_u32(f, 0))
        goto io_fail;
    for (y = 0; y < r->height; y++) {
        uint32_t src_y = r->height - 1u - y;
        for (x = 0; x < r->width; x++) {
            uint32_t c = r->pixels[(size_t)src_y * r->width + x];
            if (fputc((int)(c & 255u), f) == EOF || fputc((int)((c >> 8) & 255u), f) == EOF ||
                fputc((int)((c >> 16) & 255u), f) == EOF)
                goto io_fail;
        }
        for (x = 0; x < pad; x++)
            if (fputc(0, f) == EOF)
                goto io_fail;
    }
    if (fclose(f) != 0)
        return gfx_error(M3D_ERROR_IO, "save_bmp: failed closing output file");
    return M3D_OK;
io_fail:
    (void)fclose(f);
    return gfx_error(M3D_ERROR_IO, "save_bmp: failed writing output file");
}
M3D_Status m3d_renderer_save_ppm(const M3D_Renderer *r, const char *path) {
    FILE *f;
    uint32_t x, y;
    if (!r || !path || !path[0])
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "save_ppm: renderer and non-empty path are required");
    f = fopen(path, "wb");
    if (!f)
        return gfx_error(M3D_ERROR_IO, "save_ppm: could not open output file");
    if (fprintf(f, "P6\n%u %u\n255\n", r->width, r->height) < 0)
        goto io_fail;
    for (y = 0; y < r->height; y++)
        for (x = 0; x < r->width; x++) {
            uint32_t c = r->pixels[(size_t)y * r->width + x];
            unsigned char rgb[3] = {(unsigned char)((c >> 16) & 255u),
                                    (unsigned char)((c >> 8) & 255u),
                                    (unsigned char)(c & 255u)};
            if (fwrite(rgb, 1, 3, f) != 3)
                goto io_fail;
        }
    if (fclose(f) != 0)
        return gfx_error(M3D_ERROR_IO, "save_ppm: failed closing output file");
    return M3D_OK;
io_fail:
    (void)fclose(f);
    return gfx_error(M3D_ERROR_IO, "save_ppm: failed writing output file");
}
static M3D_Status texture_create_internal(
    uint32_t w, uint32_t h, const uint32_t *src, int linear_data, M3D_Texture **out) {
    M3D_Texture *t;
    uint64_t n;
    uint32_t level = 0;
    if (!out)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT, "texture_create: output pointer is required");
    *out = NULL;
    if (!src || w == 0 || h == 0 || w > M3D_MAX_DIMENSION || h > M3D_MAX_DIMENSION)
        return gfx_error(M3D_ERROR_INVALID_ARGUMENT,
                         "texture_create: pixel data and valid dimensions are required");
    n = (uint64_t)w * h;
    if (n > M3D_MAX_PIXELS)
        return gfx_error(M3D_ERROR_OUT_OF_RANGE,
                         "texture_create: pixel count exceeds supported limit");
    t = (M3D_Texture *)calloc(1, sizeof(*t));
    if (!t)
        return gfx_error(M3D_ERROR_OUT_OF_MEMORY, "texture_create: texture allocation failed");
    t->linear_data = linear_data ? 1 : 0;
    t->levels[0].width = w;
    t->levels[0].height = h;
    t->levels[0].pixels = (uint32_t *)malloc((size_t)n * sizeof(uint32_t));
    if (!t->levels[0].pixels) {
        free(t);
        return gfx_error(M3D_ERROR_OUT_OF_MEMORY, "texture_create: pixel buffer allocation failed");
    }
    memcpy(t->levels[0].pixels, src, (size_t)n * sizeof(uint32_t));
    t->memory_bytes = (size_t)n * sizeof(uint32_t);
    t->mip_count = 1;
    while ((w > 1u || h > 1u) && level + 1u < M3D_MAX_MIP_LEVELS) {
        M3D_TextureLevel *prev = &t->levels[level], *dst = &t->levels[level + 1u];
        uint32_t x, y;
        dst->width = w > 1u ? (w + 1u) / 2u : 1u;
        dst->height = h > 1u ? (h + 1u) / 2u : 1u;
        n = (uint64_t)dst->width * dst->height;
        if (n > M3D_MAX_PIXELS) {
            m3d_texture_destroy(t);
            return gfx_error(M3D_ERROR_OUT_OF_RANGE, "texture mipmap exceeds supported size");
        }
        dst->pixels = (uint32_t *)malloc((size_t)n * sizeof(uint32_t));
        if (!dst->pixels) {
            m3d_texture_destroy(t);
            return gfx_error(M3D_ERROR_OUT_OF_MEMORY, "texture mipmap allocation failed");
        }
        for (y = 0; y < dst->height; y++)
            for (x = 0; x < dst->width; x++) {
                float rr = 0, gg = 0, bb = 0, aa = 0;
                uint32_t sx, sy, count = 0, k;
                for (sy = 0; sy < 2; sy++)
                    for (sx = 0; sx < 2; sx++) {
                        uint32_t px = x * 2u + sx, py = y * 2u + sy;
                        if (px >= prev->width)
                            px = prev->width - 1u;
                        if (py >= prev->height)
                            py = prev->height - 1u;
                        {
                            M3D_Vec4 c = unpack_color(prev->pixels[(size_t)py * prev->width + px]);
                            rr += t->linear_data ? c.x : srgb_to_linear(c.x);
                            gg += t->linear_data ? c.y : srgb_to_linear(c.y);
                            bb += t->linear_data ? c.z : srgb_to_linear(c.z);
                            aa += c.w;
                            count++;
                        }
                    }
                rr /= count;
                gg /= count;
                bb /= count;
                aa /= count;
                {
                    M3D_Vec4 c = {t->linear_data ? rr : linear_to_srgb(rr),
                                  t->linear_data ? gg : linear_to_srgb(gg),
                                  t->linear_data ? bb : linear_to_srgb(bb),
                                  aa};
                    dst->pixels[(size_t)y * dst->width + x] = pack_color(c);
                }
                (void)k;
            }
        t->memory_bytes += (size_t)n * sizeof(uint32_t);
        t->mip_count++;
        level++;
        w = dst->width;
        h = dst->height;
    }
    *out = t;
    return M3D_OK;
}
M3D_Status m3d_texture_create(uint32_t w, uint32_t h, const uint32_t *src, M3D_Texture **out) {
    return texture_create_internal(w, h, src, 0, out);
}
M3D_Status
m3d_texture_create_linear(uint32_t w, uint32_t h, const uint32_t *src, M3D_Texture **out) {
    return texture_create_internal(w, h, src, 1, out);
}
void m3d_texture_destroy(M3D_Texture *t) {
    uint32_t i;
    if (!t)
        return;
    for (i = 0; i < t->mip_count && i < M3D_MAX_MIP_LEVELS; i++)
        free(t->levels[i].pixels);
    free(t);
}
uint32_t m3d_texture_width(const M3D_Texture *t) {
    return t && t->mip_count ? t->levels[0].width : 0;
}
uint32_t m3d_texture_height(const M3D_Texture *t) {
    return t && t->mip_count ? t->levels[0].height : 0;
}
uint32_t m3d_texture_mip_levels(const M3D_Texture *t) {
    return t ? t->mip_count : 0;
}
size_t m3d_texture_memory_bytes(const M3D_Texture *t) {
    return t ? t->memory_bytes : 0;
}
