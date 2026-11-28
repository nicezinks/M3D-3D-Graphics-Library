#include "m3d.h"
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define M3D_PI 3.14159265358979323846f
#define M3D_EPSILON 1.0e-7f
#define M3D_MAX_MESH_ITEMS 16000000u
#define M3D_MAX_SCENE_OBJECTS 1000000u

static _Thread_local char g_m3d_error[256];
static M3D_Status m3d_fail(M3D_Status status, const char *message) {
    if (message) {
        (void)snprintf(g_m3d_error, sizeof(g_m3d_error), "%s", message);
    }
    return status;
}
static int finitef(float v) {
    return isfinite(v) != 0;
}
static int vec3_finite(M3D_Vec3 v) {
    return finitef(v.x) && finitef(v.y) && finitef(v.z);
}
static int vec4_finite(M3D_Vec4 v) {
    return finitef(v.x) && finitef(v.y) && finitef(v.z) && finitef(v.w);
}

const char *m3d_version_string(void) {
    return "M3D 0.1.5 (CPU and OpenGL 3.3 renderers)";
}
const char *m3d_status_string(M3D_Status s) {
    switch (s) {
    case M3D_OK:
        return "success";
    case M3D_ERROR_INVALID_ARGUMENT:
        return "invalid argument";
    case M3D_ERROR_OUT_OF_MEMORY:
        return "out of memory";
    case M3D_ERROR_INVALID_STATE:
        return "invalid state";
    case M3D_ERROR_OUT_OF_RANGE:
        return "out of range";
    case M3D_ERROR_IO:
        return "I/O error";
    case M3D_ERROR_CORRUPT_DATA:
        return "corrupt data";
    case M3D_ERROR_UNSUPPORTED:
        return "unsupported operation";
    default:
        return "unknown status";
    }
}
const char *m3d_get_last_error(void) {
    return g_m3d_error[0] ? g_m3d_error : "no error";
}
void m3d_set_last_error(const char *message) {
    if (message)
        (void)snprintf(g_m3d_error, sizeof(g_m3d_error), "%s", message);
    else
        g_m3d_error[0] = '\0';
}
void m3d_clear_error(void) {
    g_m3d_error[0] = '\0';
}

M3D_Vec3 m3d_vec3(float x, float y, float z) {
    M3D_Vec3 v = {x, y, z};
    return v;
}
M3D_Vec3 m3d_vec3_add(M3D_Vec3 a, M3D_Vec3 b) {
    return m3d_vec3(a.x + b.x, a.y + b.y, a.z + b.z);
}
M3D_Vec3 m3d_vec3_sub(M3D_Vec3 a, M3D_Vec3 b) {
    return m3d_vec3(a.x - b.x, a.y - b.y, a.z - b.z);
}
M3D_Vec3 m3d_vec3_scale(M3D_Vec3 v, float s) {
    return m3d_vec3(v.x * s, v.y * s, v.z * s);
}
float m3d_vec3_dot(M3D_Vec3 a, M3D_Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
M3D_Vec3 m3d_vec3_cross(M3D_Vec3 a, M3D_Vec3 b) {
    return m3d_vec3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
float m3d_vec3_length(M3D_Vec3 v) {
    return sqrtf(m3d_vec3_dot(v, v));
}
M3D_Status m3d_vec3_normalize(M3D_Vec3 v, M3D_Vec3 *out) {
    double len;
    if (!out || !vec3_finite(v))
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "normalize: invalid vector or output pointer");

    len = hypot(hypot((double)v.x, (double)v.y), (double)v.z);
    if (!isfinite(len) || len <= (double)M3D_EPSILON)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "normalize: vector has near-zero length");
    *out = m3d_vec3(
        (float)((double)v.x / len), (float)((double)v.y / len), (float)((double)v.z / len));
    if (!vec3_finite(*out))
        return m3d_fail(M3D_ERROR_OUT_OF_RANGE,
                        "normalize: normalized result is not representable");
    return M3D_OK;
}

M3D_Mat4 m3d_mat4_identity(void) {
    M3D_Mat4 r = {{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}};
    return r;
}
M3D_Mat4 m3d_mat4_multiply(M3D_Mat4 a, M3D_Mat4 b) {
    M3D_Mat4 r;
    int row, col, k;
    for (col = 0; col < 4; ++col)
        for (row = 0; row < 4; ++row) {
            float sum = 0.0f;
            for (k = 0; k < 4; ++k)
                sum += a.m[k * 4 + row] * b.m[col * 4 + k];
            r.m[col * 4 + row] = sum;
        }
    return r;
}
M3D_Status m3d_mat4_perspective(float fov, float aspect, float n, float f, M3D_Mat4 *out) {
    double q, m0, m10, m14;
    M3D_Mat4 result;
    if (!out || !finitef(fov) || !finitef(aspect) || !finitef(n) || !finitef(f) || fov <= 0.01f ||
        fov >= (M3D_PI - 0.01f) || aspect <= 0.0001f || n <= 0.0f || f <= n)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "perspective: expected 0.01<fov<pi-0.01, aspect>0.0001 and 0<near<far");
    q = 1.0 / tan((double)fov * 0.5);
    m0 = q / (double)aspect;
    m10 = ((double)f + (double)n) / ((double)n - (double)f);
    m14 = (2.0 * (double)f * (double)n) / ((double)n - (double)f);
    if (!isfinite(q) || !isfinite(m0) || !isfinite(m10) || !isfinite(m14) || fabs(m0) > FLT_MAX ||
        fabs(m10) > FLT_MAX || fabs(m14) > FLT_MAX)
        return m3d_fail(M3D_ERROR_OUT_OF_RANGE,
                        "perspective: resulting projection matrix exceeds float range");
    memset(&result, 0, sizeof(result));
    result.m[0] = (float)m0;
    result.m[5] = (float)q;
    result.m[10] = (float)m10;
    result.m[11] = -1.0f;
    result.m[14] = (float)m14;
    *out = result;
    return M3D_OK;
}
M3D_Status m3d_mat4_look_at(M3D_Vec3 eye, M3D_Vec3 target, M3D_Vec3 up, M3D_Mat4 *out) {
    M3D_Vec3 f, s, u;
    M3D_Mat4 result;
    int i;
    if (!out || !vec3_finite(eye) || !vec3_finite(target) || !vec3_finite(up))
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "look_at: invalid vector or output pointer");
    if (m3d_vec3_normalize(m3d_vec3_sub(target, eye), &f) != M3D_OK)
        return m3d_fail(
            M3D_ERROR_INVALID_ARGUMENT,
            "look_at: eye and target must differ or exceed the supported numeric range");
    if (m3d_vec3_normalize(m3d_vec3_cross(f, up), &s) != M3D_OK)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "look_at: up must not be parallel to view direction");
    u = m3d_vec3_cross(s, f);
    result = m3d_mat4_identity();
    result.m[0] = s.x;
    result.m[4] = s.y;
    result.m[8] = s.z;
    result.m[1] = u.x;
    result.m[5] = u.y;
    result.m[9] = u.z;
    result.m[2] = -f.x;
    result.m[6] = -f.y;
    result.m[10] = -f.z;
    result.m[12] = -m3d_vec3_dot(s, eye);
    result.m[13] = -m3d_vec3_dot(u, eye);
    result.m[14] = m3d_vec3_dot(f, eye);
    for (i = 0; i < 16; i++)
        if (!finitef(result.m[i]))
            return m3d_fail(M3D_ERROR_OUT_OF_RANGE,
                            "look_at: resulting view matrix exceeds float range");
    *out = result;
    return M3D_OK;
}
static M3D_Mat4 mat_translate(M3D_Vec3 p) {
    M3D_Mat4 r = m3d_mat4_identity();
    r.m[12] = p.x;
    r.m[13] = p.y;
    r.m[14] = p.z;
    return r;
}
static M3D_Mat4 mat_scale(M3D_Vec3 s) {
    M3D_Mat4 r = m3d_mat4_identity();
    r.m[0] = s.x;
    r.m[5] = s.y;
    r.m[10] = s.z;
    return r;
}
static M3D_Mat4 mat_rotate_x(float a) {
    M3D_Mat4 r = m3d_mat4_identity();
    float c = cosf(a), s = sinf(a);
    r.m[5] = c;
    r.m[9] = -s;
    r.m[6] = s;
    r.m[10] = c;
    return r;
}
static M3D_Mat4 mat_rotate_y(float a) {
    M3D_Mat4 r = m3d_mat4_identity();
    float c = cosf(a), s = sinf(a);
    r.m[0] = c;
    r.m[8] = s;
    r.m[2] = -s;
    r.m[10] = c;
    return r;
}
static M3D_Mat4 mat_rotate_z(float a) {
    M3D_Mat4 r = m3d_mat4_identity();
    float c = cosf(a), s = sinf(a);
    r.m[0] = c;
    r.m[4] = -s;
    r.m[1] = s;
    r.m[5] = c;
    return r;
}
M3D_Mat4 m3d_transform_matrix(const M3D_Transform *t) {
    M3D_Mat4 r = m3d_mat4_identity();
    if (!t)
        return r;
    r = m3d_mat4_multiply(mat_translate(t->position), mat_rotate_z(t->rotation.z));
    r = m3d_mat4_multiply(r, mat_rotate_y(t->rotation.y));
    r = m3d_mat4_multiply(r, mat_rotate_x(t->rotation.x));
    r = m3d_mat4_multiply(r, mat_scale(t->scale));
    return r;
}
void m3d_transform_identity(M3D_Transform *t) {
    if (!t)
        return;
    t->position = m3d_vec3(0, 0, 0);
    t->rotation = m3d_vec3(0, 0, 0);
    t->scale = m3d_vec3(1, 1, 1);
}
M3D_Status m3d_camera_init(M3D_Camera *c, float aspect) {
    if (!c || !finitef(aspect) || aspect <= 0.0001f)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "camera_init: camera and positive aspect are required");
    memset(c, 0, sizeof(*c));
    c->position = m3d_vec3(0, 0, 5);
    c->target = m3d_vec3(0, 0, 0);
    c->up = m3d_vec3(0, 1, 0);
    c->fov_y_radians = M3D_PI / 3.0f;
    c->aspect = aspect;
    c->near_plane = 0.1f;
    c->far_plane = 1000.0f;
    if (m3d_mat4_look_at(c->position, c->target, c->up, &c->view) != M3D_OK)
        return M3D_ERROR_INVALID_ARGUMENT;
    return m3d_mat4_perspective(
        c->fov_y_radians, aspect, c->near_plane, c->far_plane, &c->projection);
}
M3D_Status m3d_camera_look_at(M3D_Camera *c, M3D_Vec3 eye, M3D_Vec3 target, M3D_Vec3 up) {
    M3D_Mat4 view;
    if (!c)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "camera_look_at: null camera");
    if (m3d_mat4_look_at(eye, target, up, &view) != M3D_OK)
        return M3D_ERROR_INVALID_ARGUMENT;
    c->position = eye;
    c->target = target;
    c->up = up;
    c->view = view;
    return M3D_OK;
}
M3D_Status m3d_camera_set_perspective(M3D_Camera *c, float fov, float aspect, float n, float f) {
    M3D_Mat4 p;
    if (!c)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "camera_set_perspective: null camera");
    if (m3d_mat4_perspective(fov, aspect, n, f, &p) != M3D_OK)
        return M3D_ERROR_INVALID_ARGUMENT;
    c->fov_y_radians = fov;
    c->aspect = aspect;
    c->near_plane = n;
    c->far_plane = f;
    c->projection = p;
    return M3D_OK;
}
M3D_Mat4 m3d_camera_view_projection(const M3D_Camera *c) {
    if (!c)
        return m3d_mat4_identity();
    return m3d_mat4_multiply(c->projection, c->view);
}

struct M3D_Mesh {
    M3D_Vertex *vertices;
    uint32_t *indices;
    uint32_t vertex_count, index_count;
    M3D_AABB bounds;
    int has_normals;
};
static M3D_Vertex default_vertex(void) {
    M3D_Vertex v;
    v.position = m3d_vec3(0, 0, 0);
    v.normal = m3d_vec3(0, 0, 0);
    v.uv = (M3D_Vec2){0, 0};
    v.color = (M3D_Vec4){1, 1, 1, 1};
    return v;
}
M3D_Status m3d_mesh_create(
    const M3D_Vertex *v, uint32_t vc, const uint32_t *idx, uint32_t ic, M3D_Mesh **out) {
    M3D_Mesh *m;
    uint32_t i;
    if (!out)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "mesh_create: out_mesh is null");
    *out = NULL;
    if (!v || vc < 3 || vc > M3D_MAX_MESH_ITEMS || ic < 3 || ic > M3D_MAX_MESH_ITEMS ||
        ic % 3u != 0u)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "mesh_create: vertices and triangle indices are required; counts must be "
                        "valid and index_count divisible by 3");
    for (i = 0; i < vc; i++) {
        if (!vec3_finite(v[i].position) || !vec3_finite(v[i].normal) || !finitef(v[i].uv.x) ||
            !finitef(v[i].uv.y) || !vec4_finite(v[i].color))
            return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                            "mesh_create: vertex contains NaN or infinity");
    }
    if (idx) {
        for (i = 0; i < ic; i++)
            if (idx[i] >= vc)
                return m3d_fail(M3D_ERROR_OUT_OF_RANGE,
                                "mesh_create: index references a vertex outside the vertex array");
    } else if (ic > vc) {
        return m3d_fail(
            M3D_ERROR_INVALID_ARGUMENT,
            "mesh_create: non-indexed triangle list requires index_count <= vertex_count");
    }
    m = (M3D_Mesh *)calloc(1, sizeof(*m));
    if (!m)
        return m3d_fail(M3D_ERROR_OUT_OF_MEMORY, "mesh_create: could not allocate mesh");
    m->vertices = (M3D_Vertex *)malloc((size_t)vc * sizeof(M3D_Vertex));
    m->indices = (uint32_t *)malloc((size_t)ic * sizeof(uint32_t));
    if (!m->vertices || !m->indices) {
        free(m->vertices);
        free(m->indices);
        free(m);
        return m3d_fail(M3D_ERROR_OUT_OF_MEMORY,
                        "mesh_create: could not allocate vertex or index buffers");
    }
    memcpy(m->vertices, v, (size_t)vc * sizeof(M3D_Vertex));
    if (idx)
        memcpy(m->indices, idx, (size_t)ic * sizeof(uint32_t));
    else
        for (i = 0; i < ic; i++)
            m->indices[i] = i;
    m->vertex_count = vc;
    m->index_count = ic;
    m->has_normals = 1;
    for (i = 0; i < vc; i++)
        if (m3d_vec3_length(m->vertices[i].normal) < 0.5f) {
            m->has_normals = 0;
            break;
        }
    (void)m3d_mesh_calculate_bounds(m);
    *out = m;
    m3d_clear_error();
    return M3D_OK;
}
M3D_Status m3d_mesh_from_vertices(const M3D_Vec3 *p, uint32_t count, M3D_Mesh **out) {
    M3D_Vertex *v;
    M3D_Status s;
    uint32_t i;
    if (out)
        *out = NULL;
    if (!p || !out || count < 3 || count % 3u != 0u || count > M3D_MAX_MESH_ITEMS)
        return m3d_fail(
            M3D_ERROR_INVALID_ARGUMENT,
            "mesh_from_vertices: positions, output and a multiple-of-3 count are required");
    v = (M3D_Vertex *)malloc((size_t)count * sizeof(*v));
    if (!v)
        return m3d_fail(M3D_ERROR_OUT_OF_MEMORY, "mesh_from_vertices: allocation failed");
    for (i = 0; i < count; i++) {
        v[i] = default_vertex();
        v[i].position = p[i];
    }
    s = m3d_mesh_create(v, count, NULL, count, out);
    free(v);
    if (s == M3D_OK)
        s = m3d_mesh_calculate_normals(*out);
    return s;
}
M3D_Status m3d_mesh_create_cube(float e, M3D_Mesh **out) {
    static const float p[24][3] = {{-1, -1, 1},  {1, -1, 1},  {1, 1, 1},  {-1, 1, 1},   {1, -1, -1},
                                   {-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}, {-1, -1, -1}, {-1, -1, 1},
                                   {-1, 1, 1},   {-1, 1, -1}, {1, -1, 1}, {1, -1, -1},  {1, 1, -1},
                                   {1, 1, 1},    {-1, 1, 1},  {1, 1, 1},  {1, 1, -1},   {-1, 1, -1},
                                   {-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}};
    static const uint32_t ix[36] = {0,  1,  2,  0,  2,  3,  4,  5,  6,  4,  6,  7,
                                    8,  9,  10, 8,  10, 11, 12, 13, 14, 12, 14, 15,
                                    16, 17, 18, 16, 18, 19, 20, 21, 22, 20, 22, 23};
    M3D_Vertex v[24];
    uint32_t i;
    if (out)
        *out = NULL;
    if (!finitef(e) || e <= 0.0f || !out)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "mesh_create_cube: edge length must be finite and positive and output "
                        "pointer is required");
    for (i = 0; i < 24; i++) {
        static const float uv[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
        v[i] = default_vertex();
        v[i].position = m3d_vec3(p[i][0] * e * 0.5f, p[i][1] * e * 0.5f, p[i][2] * e * 0.5f);
        v[i].uv = (M3D_Vec2){uv[i % 4u][0], uv[i % 4u][1]};
    }
    {
        M3D_Status st = m3d_mesh_create(v, 24, ix, 36, out);
        if (st != M3D_OK)
            return st;
    }
    return m3d_mesh_calculate_normals(*out);
}
M3D_Status m3d_mesh_create_plane(float w, float d, uint32_t sx, uint32_t sz, M3D_Mesh **out) {
    M3D_Vertex *v;
    uint32_t *ix;
    uint32_t vc, ic, x, z, k = 0;
    if (out)
        *out = NULL;
    if (!out || !finitef(w) || !finitef(d) || w <= 0 || d <= 0 || sx < 1 || sz < 1 || sx > 1024 ||
        sz > 1024)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "mesh_create_plane: positive size and segment counts in [1,1024] required");
    if ((uint64_t)(sx + 1u) * (sz + 1u) > M3D_MAX_MESH_ITEMS ||
        (uint64_t)sx * sz * 6u > M3D_MAX_MESH_ITEMS)
        return m3d_fail(M3D_ERROR_OUT_OF_RANGE, "mesh_create_plane: requested grid is too large");
    vc = (sx + 1u) * (sz + 1u);
    ic = sx * sz * 6u;
    v = (M3D_Vertex *)malloc((size_t)vc * sizeof(*v));
    ix = (uint32_t *)malloc((size_t)ic * sizeof(*ix));
    if (!v || !ix) {
        free(v);
        free(ix);
        return m3d_fail(M3D_ERROR_OUT_OF_MEMORY, "mesh_create_plane: allocation failed");
    }
    for (z = 0; z <= sz; z++)
        for (x = 0; x <= sx; x++) {
            uint32_t n = z * (sx + 1u) + x;
            v[n] = default_vertex();
            v[n].position =
                m3d_vec3(((float)x / (float)sx - 0.5f) * w, 0, ((float)z / (float)sz - 0.5f) * d);
            v[n].uv = (M3D_Vec2){(float)x / (float)sx, (float)z / (float)sz};
            v[n].normal = m3d_vec3(0, 1, 0);
        }
    for (z = 0; z < sz; z++)
        for (x = 0; x < sx; x++) {
            uint32_t a = z * (sx + 1u) + x, b = a + 1u, c = a + (sx + 1u), dd = c + 1u;
            ix[k++] = a;
            ix[k++] = c;
            ix[k++] = b;
            ix[k++] = b;
            ix[k++] = c;
            ix[k++] = dd;
        }
    {
        M3D_Status st = m3d_mesh_create(v, vc, ix, ic, out);
        free(v);
        free(ix);
        if (st != M3D_OK)
            return st;
    }
    return m3d_mesh_calculate_normals(*out);
}
M3D_Status m3d_mesh_create_sphere(float radius, uint32_t rings, uint32_t segments, M3D_Mesh **out) {
    M3D_Vertex *vertices;
    uint32_t *indices, vc, ic, y, x, k = 0;
    uint64_t vc64, ic64;
    M3D_Status st;
    if (!out)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "mesh_create_sphere: output pointer is required");
    *out = NULL;
    if (!finitef(radius) || radius <= 0.0f || rings < 3u || segments < 6u || rings > 256u ||
        segments > 256u)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "mesh_create_sphere: radius must be positive and tessellation must be "
                        "rings 3..256, segments 6..256");
    vc64 = (uint64_t)(rings + 1u) * (uint64_t)(segments + 1u);
    ic64 = (uint64_t)rings * (uint64_t)segments * 6u;
    if (vc64 > M3D_MAX_MESH_ITEMS || ic64 > M3D_MAX_MESH_ITEMS)
        return m3d_fail(M3D_ERROR_OUT_OF_RANGE,
                        "mesh_create_sphere: requested tessellation exceeds mesh limit");
    vc = (uint32_t)vc64;
    ic = (uint32_t)ic64;
    vertices = (M3D_Vertex *)calloc(vc, sizeof(*vertices));
    indices = (uint32_t *)malloc((size_t)ic * sizeof(*indices));
    if (!vertices || !indices) {
        free(vertices);
        free(indices);
        return m3d_fail(M3D_ERROR_OUT_OF_MEMORY, "mesh_create_sphere: allocation failed");
    }
    for (y = 0; y <= rings; y++)
        for (x = 0; x <= segments; x++) {
            float v = (float)y / (float)rings, u = (float)x / (float)segments, phi = M3D_PI * v,
                  theta = 2.0f * M3D_PI * u, sinfp = sinf(phi);
            M3D_Vec3 n = {sinfp * sinf(theta), cosf(phi), sinfp * cosf(theta)};
            M3D_Vertex *q = &vertices[y * (segments + 1u) + x];
            q->position = m3d_vec3_scale(n, radius);
            q->normal = n;
            q->uv = (M3D_Vec2){u, 1.0f - v};
            q->color = (M3D_Vec4){1, 1, 1, 1};
        }
    for (y = 0; y < rings; y++)
        for (x = 0; x < segments; x++) {
            uint32_t a = y * (segments + 1u) + x, b = (y + 1u) * (segments + 1u) + x, c = a + 1u,
                     d = b + 1u;
            indices[k++] = a;
            indices[k++] = b;
            indices[k++] = c;
            indices[k++] = c;
            indices[k++] = b;
            indices[k++] = d;
        }
    st = m3d_mesh_create(vertices, vc, indices, ic, out);
    free(vertices);
    free(indices);
    return st;
}

M3D_Status m3d_mesh_clone(const M3D_Mesh *m, M3D_Mesh **out) {
    if (out)
        *out = NULL;
    if (!m || !out)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "mesh_clone: mesh and output pointer are required");
    return m3d_mesh_create(m->vertices, m->vertex_count, m->indices, m->index_count, out);
}
M3D_Status m3d_mesh_merge(const M3D_Mesh *a, const M3D_Mesh *b, M3D_Mesh **out) {
    M3D_Vertex *v;
    uint32_t *ix, i, vc, ic;
    M3D_Status st;
    if (out)
        *out = NULL;
    if (!a || !b || !out)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "mesh_merge: both meshes and output are required");
    if (UINT32_MAX - a->vertex_count < b->vertex_count ||
        UINT32_MAX - a->index_count < b->index_count)
        return m3d_fail(M3D_ERROR_OUT_OF_RANGE, "mesh_merge: count overflow");
    vc = a->vertex_count + b->vertex_count;
    ic = a->index_count + b->index_count;
    if (vc > M3D_MAX_MESH_ITEMS || ic > M3D_MAX_MESH_ITEMS)
        return m3d_fail(M3D_ERROR_OUT_OF_RANGE, "mesh_merge: merged mesh exceeds safety limit");
    v = (M3D_Vertex *)malloc((size_t)vc * sizeof(*v));
    ix = (uint32_t *)malloc((size_t)ic * sizeof(*ix));
    if (!v || !ix) {
        free(v);
        free(ix);
        return m3d_fail(M3D_ERROR_OUT_OF_MEMORY, "mesh_merge: allocation failed");
    }
    memcpy(v, a->vertices, (size_t)a->vertex_count * sizeof(*v));
    memcpy(v + a->vertex_count, b->vertices, (size_t)b->vertex_count * sizeof(*v));
    memcpy(ix, a->indices, (size_t)a->index_count * sizeof(*ix));
    for (i = 0; i < b->index_count; i++)
        ix[a->index_count + i] = b->indices[i] + a->vertex_count;
    st = m3d_mesh_create(v, vc, ix, ic, out);
    free(v);
    free(ix);
    return st;
}
void m3d_mesh_destroy(M3D_Mesh *m) {
    if (!m)
        return;
    free(m->vertices);
    free(m->indices);
    free(m);
}
M3D_Status m3d_mesh_get_info(const M3D_Mesh *m, M3D_MeshInfo *o) {
    if (!m || !o)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "mesh_get_info: invalid argument");
    o->vertex_count = m->vertex_count;
    o->index_count = m->index_count;
    o->triangle_count = m->index_count / 3u;
    o->bounds = m->bounds;
    o->has_normals = m->has_normals;
    return M3D_OK;
}
M3D_Status m3d_mesh_get_data(const M3D_Mesh *m, const M3D_Vertex **v, const uint32_t **i) {
    if (!m || !v || !i)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "mesh_get_data: invalid argument");
    *v = m->vertices;
    *i = m->indices;
    return M3D_OK;
}
M3D_Status m3d_mesh_calculate_bounds(M3D_Mesh *m) {
    uint32_t i;
    M3D_Vec3 mn, mx;
    if (!m || !m->vertices || !m->vertex_count)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "mesh_calculate_bounds: invalid mesh");
    mn = mx = m->vertices[0].position;
    for (i = 1; i < m->vertex_count; i++) {
        M3D_Vec3 p = m->vertices[i].position;
        if (p.x < mn.x)
            mn.x = p.x;
        if (p.y < mn.y)
            mn.y = p.y;
        if (p.z < mn.z)
            mn.z = p.z;
        if (p.x > mx.x)
            mx.x = p.x;
        if (p.y > mx.y)
            mx.y = p.y;
        if (p.z > mx.z)
            mx.z = p.z;
    }
    m->bounds.min = mn;
    m->bounds.max = mx;
    return M3D_OK;
}
M3D_Status m3d_mesh_calculate_normals(M3D_Mesh *m) {
    uint32_t i;
    if (!m || !m->vertices || !m->indices)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "mesh_calculate_normals: invalid mesh");
    for (i = 0; i < m->vertex_count; i++)
        m->vertices[i].normal = m3d_vec3(0, 0, 0);
    for (i = 0; i < m->index_count; i += 3) {
        uint32_t ia = m->indices[i], ib = m->indices[i + 1], ic = m->indices[i + 2];
        M3D_Vec3 a = m->vertices[ia].position, b = m->vertices[ib].position,
                 c = m->vertices[ic].position;
        double abx = (double)b.x - (double)a.x, aby = (double)b.y - (double)a.y,
               abz = (double)b.z - (double)a.z;
        double acx = (double)c.x - (double)a.x, acy = (double)c.y - (double)a.y,
               acz = (double)c.z - (double)a.z;
        double nx = aby * acz - abz * acy, ny = abz * acx - abx * acz, nz = abx * acy - aby * acx;
        double length = hypot(hypot(nx, ny), nz);
        if (isfinite(length) && length > DBL_MIN) {

            M3D_Vec3 n = {(float)(nx / length), (float)(ny / length), (float)(nz / length)};
            m->vertices[ia].normal = m3d_vec3_add(m->vertices[ia].normal, n);
            m->vertices[ib].normal = m3d_vec3_add(m->vertices[ib].normal, n);
            m->vertices[ic].normal = m3d_vec3_add(m->vertices[ic].normal, n);
        }
    }
    for (i = 0; i < m->vertex_count; i++) {
        M3D_Vec3 n;
        if (m3d_vec3_normalize(m->vertices[i].normal, &n) == M3D_OK)
            m->vertices[i].normal = n;
        else
            m->vertices[i].normal = m3d_vec3(0, 1, 0);
    }
    m->has_normals = 1;
    return M3D_OK;
}
M3D_Status m3d_mesh_validate(const M3D_Mesh *m) {
    uint32_t i;
    if (!m || !m->vertices || !m->indices || m->vertex_count < 3 || m->index_count < 3 ||
        m->index_count % 3)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "mesh_validate: missing data or invalid triangle count");
    for (i = 0; i < m->vertex_count; i++)
        if (!vec3_finite(m->vertices[i].position) || !vec3_finite(m->vertices[i].normal) ||
            !finitef(m->vertices[i].uv.x) || !finitef(m->vertices[i].uv.y) ||
            !vec4_finite(m->vertices[i].color))
            return m3d_fail(M3D_ERROR_CORRUPT_DATA, "mesh_validate: non-finite vertex data");
    for (i = 0; i < m->index_count; i++)
        if (m->indices[i] >= m->vertex_count)
            return m3d_fail(M3D_ERROR_CORRUPT_DATA, "mesh_validate: index is outside vertex range");
    return M3D_OK;
}

M3D_Status
m3d_ray_cast_mesh(M3D_Ray ray, const M3D_Mesh *mesh, M3D_RayHit *out_hit, int *out_has_hit) {
    double direction_length, best = DBL_MAX;
    uint32_t i, hit_triangle = 0;
    M3D_RayHit result;
    int found = 0;
    if (!mesh || !out_hit || !out_has_hit || !vec3_finite(ray.origin) ||
        !vec3_finite(ray.direction))
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "ray_cast_mesh: invalid mesh, ray or output pointer");
    direction_length =
        hypot(hypot((double)ray.direction.x, (double)ray.direction.y), (double)ray.direction.z);
    if (!isfinite(direction_length) || direction_length <= (double)M3D_EPSILON)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "ray_cast_mesh: ray direction must be non-zero and finite");
    memset(&result, 0, sizeof(result));
    for (i = 0; i < mesh->index_count; i += 3u) {
        const M3D_Vertex *va = &mesh->vertices[mesh->indices[i]];
        const M3D_Vertex *vb = &mesh->vertices[mesh->indices[i + 1u]];
        const M3D_Vertex *vc = &mesh->vertices[mesh->indices[i + 2u]];
        double e1x = (double)vb->position.x - (double)va->position.x;
        double e1y = (double)vb->position.y - (double)va->position.y;
        double e1z = (double)vb->position.z - (double)va->position.z;
        double e2x = (double)vc->position.x - (double)va->position.x;
        double e2y = (double)vc->position.y - (double)va->position.y;
        double e2z = (double)vc->position.z - (double)va->position.z;
        double px = (double)ray.direction.y * e2z - (double)ray.direction.z * e2y;
        double py = (double)ray.direction.z * e2x - (double)ray.direction.x * e2z;
        double pz = (double)ray.direction.x * e2y - (double)ray.direction.y * e2x;
        double det = e1x * px + e1y * py + e1z * pz;
        double tx, ty, tz, u, v, qx, qy, qz, t;
        if (fabs(det) <= 1.0e-12)
            continue;
        tx = (double)ray.origin.x - (double)va->position.x;
        ty = (double)ray.origin.y - (double)va->position.y;
        tz = (double)ray.origin.z - (double)va->position.z;
        u = (tx * px + ty * py + tz * pz) / det;
        if (u < 0.0 || u > 1.0)
            continue;
        qx = ty * e1z - tz * e1y;
        qy = tz * e1x - tx * e1z;
        qz = tx * e1y - ty * e1x;
        v = ((double)ray.direction.x * qx + (double)ray.direction.y * qy +
             (double)ray.direction.z * qz) /
            det;
        if (v < 0.0 || u + v > 1.0)
            continue;
        t = (e2x * qx + e2y * qy + e2z * qz) / det;
        if (t < 0.0 || t >= best)
            continue;
        best = t;
        hit_triangle = i / 3u;
        result.barycentric = (M3D_Vec3){(float)(1.0 - u - v), (float)u, (float)v};
        result.position = (M3D_Vec3){(float)((double)ray.origin.x + (double)ray.direction.x * t),
                                     (float)((double)ray.origin.y + (double)ray.direction.y * t),
                                     (float)((double)ray.origin.z + (double)ray.direction.z * t)};
        {
            M3D_Vec3 n = {
                va->normal.x * result.barycentric.x + vb->normal.x * result.barycentric.y +
                    vc->normal.x * result.barycentric.z,
                va->normal.y * result.barycentric.x + vb->normal.y * result.barycentric.y +
                    vc->normal.y * result.barycentric.z,
                va->normal.z * result.barycentric.x + vb->normal.z * result.barycentric.y +
                    vc->normal.z * result.barycentric.z};
            if (m3d_vec3_normalize(n, &result.normal) != M3D_OK) {
                M3D_Vec3 face = {(float)(e1y * e2z - e1z * e2y),
                                 (float)(e1z * e2x - e1x * e2z),
                                 (float)(e1x * e2y - e1y * e2x)};
                if (m3d_vec3_normalize(face, &result.normal) != M3D_OK)
                    result.normal = m3d_vec3(0, 1, 0);
            }
        }
        found = 1;
    }
    if (found) {
        result.distance = (best > (double)FLT_MAX) ? FLT_MAX : (float)best;
        result.triangle_index = hit_triangle;
        *out_hit = result;
    } else
        memset(out_hit, 0, sizeof(*out_hit));
    *out_has_hit = found;
    m3d_clear_error();
    return M3D_OK;
}

void m3d_material_init(M3D_Material *m) {
    if (!m)
        return;
    m->base_color = (M3D_Vec4){1, 1, 1, 1};
    m->roughness = 0.7f;
    m->metallic = 0.0f;
    m->opacity = 1.0f;
    m->emissive = 0.0f;
    m->emissive_color = m3d_vec3(0, 0, 0);
    m->diffuse_map = NULL;
    m->normal_map = NULL;
    m->orm_map = NULL;
    m->clearcoat = 0.0f;
    m->sheen = 0.0f;
}
M3D_Status m3d_material_set_roughness(M3D_Material *m, float v) {
    if (!m || !finitef(v) || v < 0 || v > 1)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "material roughness must be in [0,1]");
    m->roughness = v;
    return M3D_OK;
}
M3D_Status m3d_material_set_metallic(M3D_Material *m, float v) {
    if (!m || !finitef(v) || v < 0 || v > 1)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "material metallic must be in [0,1]");
    m->metallic = v;
    return M3D_OK;
}
M3D_Status m3d_material_set_opacity(M3D_Material *m, float v) {
    if (!m || !finitef(v) || v < 0 || v > 1)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "material opacity must be in [0,1]");
    m->opacity = v;
    return M3D_OK;
}
M3D_Status m3d_material_set_emission(M3D_Material *m, float v, M3D_Vec3 c) {
    if (!m || !finitef(v) || v < 0 || !vec3_finite(c) || c.x < 0 || c.y < 0 || c.z < 0)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "material emission must be non-negative and finite");
    m->emissive = v;
    m->emissive_color = c;
    return M3D_OK;
}
M3D_Status m3d_material_set_clearcoat(M3D_Material *m, float v) {
    if (!m || !finitef(v) || v < 0 || v > 1)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "material clearcoat must be in [0,1]");
    m->clearcoat = v;
    return M3D_OK;
}
M3D_Status m3d_material_set_sheen(M3D_Material *m, float v) {
    if (!m || !finitef(v) || v < 0 || v > 1)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "material sheen must be in [0,1]");
    m->sheen = v;
    return M3D_OK;
}

typedef struct M3D_SceneEntry {
    M3D_ObjectId id;
    char name[M3D_MAX_NAME];
    const M3D_Mesh *mesh;
    M3D_Transform transform;
    M3D_Material material;
    int visible;
} M3D_SceneEntry;
struct M3D_Scene {
    M3D_SceneEntry *items;
    uint32_t count, capacity;
    M3D_ObjectId next_id;
};
M3D_Status m3d_scene_create(M3D_Scene **out) {
    M3D_Scene *s;
    if (!out)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "scene_create: null output");
    *out = NULL;
    s = (M3D_Scene *)calloc(1, sizeof(*s));
    if (!s)
        return m3d_fail(M3D_ERROR_OUT_OF_MEMORY, "scene_create: allocation failed");
    s->next_id = 1;
    *out = s;
    return M3D_OK;
}
void m3d_scene_destroy(M3D_Scene *s) {
    if (!s)
        return;
    free(s->items);
    free(s);
}
static int valid_transform(const M3D_Transform *t) {
    return t && vec3_finite(t->position) && vec3_finite(t->rotation) && vec3_finite(t->scale) &&
           fabsf(t->scale.x) > M3D_EPSILON && fabsf(t->scale.y) > M3D_EPSILON &&
           fabsf(t->scale.z) > M3D_EPSILON;
}
static int valid_material(const M3D_Material *m) {
    return m && vec4_finite(m->base_color) && finitef(m->roughness) && m->roughness >= 0.0f &&
           m->roughness <= 1.0f && finitef(m->metallic) && m->metallic >= 0.0f &&
           m->metallic <= 1.0f && finitef(m->opacity) && m->opacity >= 0.0f && m->opacity <= 1.0f &&
           finitef(m->emissive) && m->emissive >= 0.0f && vec3_finite(m->emissive_color) &&
           m->emissive_color.x >= 0.0f && m->emissive_color.y >= 0.0f &&
           m->emissive_color.z >= 0.0f && finitef(m->clearcoat) && m->clearcoat >= 0.0f &&
           m->clearcoat <= 1.0f && finitef(m->sheen) && m->sheen >= 0.0f && m->sheen <= 1.0f;
}
M3D_Status m3d_scene_add(M3D_Scene *s,
                         const char *name,
                         const M3D_Mesh *mesh,
                         const M3D_Transform *t,
                         const M3D_Material *mat,
                         M3D_ObjectId *out_id) {
    M3D_SceneEntry *p;
    uint32_t cap;
    if (out_id)
        *out_id = M3D_INVALID_OBJECT_ID;
    if (!s || !mesh || !out_id || !valid_transform(t))
        return m3d_fail(
            M3D_ERROR_INVALID_ARGUMENT,
            "scene_add: scene, mesh, id output and finite non-zero transform are required");
    if (mat && !valid_material(mat))
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "scene_add: material contains invalid numeric values");
    if (m3d_mesh_validate(mesh) != M3D_OK)
        return M3D_ERROR_CORRUPT_DATA;
    if (s->count >= M3D_MAX_SCENE_OBJECTS)
        return m3d_fail(M3D_ERROR_OUT_OF_RANGE, "scene_add: scene object limit reached");
    if (s->next_id == 0)
        return m3d_fail(M3D_ERROR_OUT_OF_RANGE, "scene_add: object ID space exhausted");
    if (s->count == s->capacity) {
        cap = s->capacity ? s->capacity * 2u : 16u;
        if (cap < s->capacity || cap > M3D_MAX_SCENE_OBJECTS)
            cap = M3D_MAX_SCENE_OBJECTS;
        p = (M3D_SceneEntry *)realloc(s->items, (size_t)cap * sizeof(*p));
        if (!p)
            return m3d_fail(M3D_ERROR_OUT_OF_MEMORY, "scene_add: object array allocation failed");
        s->items = p;
        s->capacity = cap;
    }
    p = &s->items[s->count++];
    memset(p, 0, sizeof(*p));
    p->id = s->next_id++;
    p->mesh = mesh;
    p->transform = *t;
    p->visible = 1;
    if (name)
        (void)snprintf(p->name, sizeof(p->name), "%s", name);
    if (mat)
        p->material = *mat;
    else
        m3d_material_init(&p->material);
    *out_id = p->id;
    return M3D_OK;
}
static int scene_find(const M3D_Scene *s, M3D_ObjectId id) {
    uint32_t i;
    if (!s || id == 0)
        return -1;
    for (i = 0; i < s->count; i++)
        if (s->items[i].id == id)
            return (int)i;
    return -1;
}
M3D_Status m3d_scene_remove(M3D_Scene *s, M3D_ObjectId id) {
    int n;
    if (!s)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "scene_remove: null scene");
    n = scene_find(s, id);
    if (n < 0)
        return m3d_fail(M3D_ERROR_OUT_OF_RANGE, "scene_remove: object ID not found");
    if ((uint32_t)n + 1u < s->count)
        memmove(&s->items[n],
                &s->items[n + 1],
                (size_t)(s->count - (uint32_t)n - 1u) * sizeof(*s->items));
    s->count--;
    return M3D_OK;
}
M3D_Status m3d_scene_set_transform(M3D_Scene *s, M3D_ObjectId id, const M3D_Transform *t) {
    int n;
    if (!s || !valid_transform(t))
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "scene_set_transform: invalid scene or transform");
    n = scene_find(s, id);
    if (n < 0)
        return m3d_fail(M3D_ERROR_OUT_OF_RANGE, "scene_set_transform: object ID not found");
    s->items[n].transform = *t;
    return M3D_OK;
}
M3D_Status m3d_scene_set_material(M3D_Scene *s, M3D_ObjectId id, const M3D_Material *mat) {
    int n;
    if (!s || !valid_material(mat))
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "scene_set_material: invalid scene or material");
    n = scene_find(s, id);
    if (n < 0)
        return m3d_fail(M3D_ERROR_OUT_OF_RANGE, "scene_set_material: object ID not found");
    s->items[n].material = *mat;
    return M3D_OK;
}
M3D_Status m3d_scene_set_visibility(M3D_Scene *s, M3D_ObjectId id, int v) {
    int n;
    if (!s || (v != 0 && v != 1))
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT,
                        "scene_set_visibility: visibility must be 0 or 1");
    n = scene_find(s, id);
    if (n < 0)
        return m3d_fail(M3D_ERROR_OUT_OF_RANGE, "scene_set_visibility: object ID not found");
    s->items[n].visible = v;
    return M3D_OK;
}
uint32_t m3d_scene_count(const M3D_Scene *s) {
    return s ? s->count : 0;
}
M3D_Status m3d_scene_get_object(const M3D_Scene *s, uint32_t i, M3D_SceneObjectInfo *out) {
    if (!s || !out)
        return m3d_fail(M3D_ERROR_INVALID_ARGUMENT, "scene_get_object: invalid argument");
    if (i >= s->count)
        return m3d_fail(M3D_ERROR_OUT_OF_RANGE, "scene_get_object: index outside scene");
    out->id = s->items[i].id;
    out->name = s->items[i].name;
    out->mesh = s->items[i].mesh;
    out->transform = s->items[i].transform;
    out->material = s->items[i].material;
    out->visible = s->items[i].visible;
    return M3D_OK;
}

int m3d_aabb_intersects(M3D_AABB a, M3D_AABB b) {
    if (!vec3_finite(a.min) || !vec3_finite(a.max) || !vec3_finite(b.min) || !vec3_finite(b.max) ||
        a.min.x > a.max.x || a.min.y > a.max.y || a.min.z > a.max.z || b.min.x > b.max.x ||
        b.min.y > b.max.y || b.min.z > b.max.z)
        return 0;
    return (a.min.x <= b.max.x && a.max.x >= b.min.x) &&
           (a.min.y <= b.max.y && a.max.y >= b.min.y) && (a.min.z <= b.max.z && a.max.z >= b.min.z);
}
int m3d_ray_intersects_aabb(M3D_Ray ray, M3D_AABB b, float *out_d) {
    double tmin = 0.0, tmax = DBL_MAX;
    double o[3] = {(double)ray.origin.x, (double)ray.origin.y, (double)ray.origin.z};
    double d[3] = {(double)ray.direction.x, (double)ray.direction.y, (double)ray.direction.z};
    double mn[3] = {(double)b.min.x, (double)b.min.y, (double)b.min.z};
    double mx[3] = {(double)b.max.x, (double)b.max.y, (double)b.max.z};
    int i;
    double direction_length;
    if (!vec3_finite(ray.origin) || !vec3_finite(ray.direction) || !vec3_finite(b.min) ||
        !vec3_finite(b.max) || b.min.x > b.max.x || b.min.y > b.max.y || b.min.z > b.max.z)
        return 0;
    direction_length = hypot(hypot(d[0], d[1]), d[2]);
    if (!isfinite(direction_length) || direction_length <= (double)M3D_EPSILON)
        return 0;
    for (i = 0; i < 3; i++) {
        if (d[i] == 0.0) {
            if (o[i] < mn[i] || o[i] > mx[i])
                return 0;
        } else {
            double inv = 1.0 / d[i], t1 = (mn[i] - o[i]) * inv, t2 = (mx[i] - o[i]) * inv;
            if (t1 > t2) {
                double q = t1;
                t1 = t2;
                t2 = q;
            }
            if (t1 > tmin)
                tmin = t1;
            if (t2 < tmax)
                tmax = t2;
            if (tmax < tmin)
                return 0;
        }
    }
    if (out_d)
        *out_d = (tmin > (double)FLT_MAX) ? FLT_MAX : (float)tmin;
    return 1;
}
