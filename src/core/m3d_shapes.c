#include "m3d.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#define M3D_SHAPE_PI 3.14159265358979323846f
#define M3D_SHAPE_MAX_ITEMS 16000000u

static int valid_shape_value(float value) {
    return isfinite(value) != 0;
}

M3D_Status m3d_mesh_create_cylinder(float radius,
                                    float height,
                                    uint32_t segments,
                                    M3D_Mesh **out_mesh) {
    M3D_Vertex *vertices;
    uint32_t *indices;
    uint32_t ring_count, vertex_count, index_count, side_index_count, cursor, i;
    M3D_Status status;
    if (!out_mesh)
        return M3D_ERROR_INVALID_ARGUMENT;
    *out_mesh = NULL;
    if (!valid_shape_value(radius) || !valid_shape_value(height) || radius <= 0.0f ||
        height <= 0.0f || segments < 3u || segments > 4096u)
        return M3D_ERROR_INVALID_ARGUMENT;
    ring_count = segments + 1u;
    vertex_count = ring_count * 2u + 2u * (segments + 2u);
    side_index_count = segments * 6u;
    index_count = side_index_count + segments * 6u;
    if (vertex_count > M3D_SHAPE_MAX_ITEMS || index_count > M3D_SHAPE_MAX_ITEMS)
        return M3D_ERROR_OUT_OF_RANGE;
    vertices = (M3D_Vertex *)calloc(vertex_count, sizeof(*vertices));
    indices = (uint32_t *)malloc((size_t)index_count * sizeof(*indices));
    if (!vertices || !indices) {
        free(vertices);
        free(indices);
        return M3D_ERROR_OUT_OF_MEMORY;
    }
    for (i = 0; i <= segments; ++i) {
        float angle = 2.0f * M3D_SHAPE_PI * (float)i / (float)segments;
        float x = cosf(angle), z = sinf(angle);
        M3D_Vertex *bottom = &vertices[i];
        M3D_Vertex *top = &vertices[ring_count + i];
        bottom->position = m3d_vec3(x * radius, -height * 0.5f, z * radius);
        top->position = m3d_vec3(x * radius, height * 0.5f, z * radius);
        bottom->normal = m3d_vec3(x, 0.0f, z);
        top->normal = bottom->normal;
        bottom->uv = (M3D_Vec2){(float)i / (float)segments, 0.0f};
        top->uv = (M3D_Vec2){(float)i / (float)segments, 1.0f};
        bottom->color = (M3D_Vec4){1, 1, 1, 1};
        top->color = bottom->color;
    }
    cursor = 0;
    for (i = 0; i < segments; ++i) {
        uint32_t b0 = i, b1 = i + 1u;
        uint32_t t0 = ring_count + i, t1 = ring_count + i + 1u;
        indices[cursor++] = b0;
        indices[cursor++] = t0;
        indices[cursor++] = t1;
        indices[cursor++] = b0;
        indices[cursor++] = t1;
        indices[cursor++] = b1;
    }
    {
        uint32_t top_center = ring_count * 2u;
        uint32_t top_ring = top_center + 1u;
        uint32_t bottom_center = top_ring + segments;
        uint32_t bottom_ring = bottom_center + 1u;
        vertices[top_center].position = m3d_vec3(0.0f, height * 0.5f, 0.0f);
        vertices[top_center].normal = m3d_vec3(0.0f, 1.0f, 0.0f);
        vertices[top_center].color = (M3D_Vec4){1, 1, 1, 1};
        vertices[bottom_center].position = m3d_vec3(0.0f, -height * 0.5f, 0.0f);
        vertices[bottom_center].normal = m3d_vec3(0.0f, -1.0f, 0.0f);
        vertices[bottom_center].color = (M3D_Vec4){1, 1, 1, 1};
        for (i = 0; i < segments; ++i) {
            float angle = 2.0f * M3D_SHAPE_PI * (float)i / (float)segments;
            vertices[top_ring + i].position = m3d_vec3(cosf(angle) * radius,
                                                       height * 0.5f,
                                                       sinf(angle) * radius);
            vertices[top_ring + i].normal = m3d_vec3(0, 1, 0);
            vertices[top_ring + i].uv = (M3D_Vec2){0.5f + 0.5f * cosf(angle),
                                                   0.5f + 0.5f * sinf(angle)};
            vertices[top_ring + i].color = (M3D_Vec4){1, 1, 1, 1};
            vertices[bottom_ring + i].position = m3d_vec3(cosf(angle) * radius,
                                                          -height * 0.5f,
                                                          sinf(angle) * radius);
            vertices[bottom_ring + i].normal = m3d_vec3(0, -1, 0);
            vertices[bottom_ring + i].uv = vertices[top_ring + i].uv;
            vertices[bottom_ring + i].color = (M3D_Vec4){1, 1, 1, 1};
        }
        for (i = 0; i < segments; ++i) {
            uint32_t next = (i + 1u) % segments;
            indices[cursor++] = top_center;
            indices[cursor++] = top_ring + next;
            indices[cursor++] = top_ring + i;
            indices[cursor++] = bottom_center;
            indices[cursor++] = bottom_ring + i;
            indices[cursor++] = bottom_ring + next;
        }
    }
    status = m3d_mesh_create(vertices, vertex_count, indices, index_count, out_mesh);
    free(vertices);
    free(indices);
    return status;
}

M3D_Status m3d_mesh_create_cone(float radius,
                                float height,
                                uint32_t segments,
                                M3D_Mesh **out_mesh) {
    M3D_Vertex *vertices;
    uint32_t *indices;
    uint32_t vertex_count, index_count, side_count, base_center, base_ring, cursor = 0, i;
    M3D_Status status;
    if (!out_mesh)
        return M3D_ERROR_INVALID_ARGUMENT;
    *out_mesh = NULL;
    if (!valid_shape_value(radius) || !valid_shape_value(height) || radius <= 0.0f ||
        height <= 0.0f || segments < 3u || segments > 4096u)
        return M3D_ERROR_INVALID_ARGUMENT;
    side_count = segments * 3u;
    base_center = side_count;
    base_ring = base_center + 1u;
    vertex_count = base_ring + segments;
    index_count = segments * 6u;
    if (vertex_count > M3D_SHAPE_MAX_ITEMS || index_count > M3D_SHAPE_MAX_ITEMS)
        return M3D_ERROR_OUT_OF_RANGE;
    vertices = (M3D_Vertex *)calloc(vertex_count, sizeof(*vertices));
    indices = (uint32_t *)malloc((size_t)index_count * sizeof(*indices));
    if (!vertices || !indices) {
        free(vertices);
        free(indices);
        return M3D_ERROR_OUT_OF_MEMORY;
    }
    for (i = 0; i < segments; ++i) {
        float a0 = 2.0f * M3D_SHAPE_PI * (float)i / (float)segments;
        float a1 = 2.0f * M3D_SHAPE_PI * (float)(i + 1u) / (float)segments;
        float x0 = cosf(a0), z0 = sinf(a0);
        float x1 = cosf(a1), z1 = sinf(a1);
        M3D_Vec3 side_normal;
        uint32_t base = i * 3u;
        if (m3d_vec3_normalize(m3d_vec3(x0 + x1, radius * 2.0f / height, z0 + z1),
                               &side_normal) != M3D_OK)
            side_normal = m3d_vec3(x0, 0.0f, z0);
        vertices[base].position = m3d_vec3(x0 * radius, -height * 0.5f, z0 * radius);
        vertices[base + 1u].position = m3d_vec3(x1 * radius, -height * 0.5f, z1 * radius);
        vertices[base + 2u].position = m3d_vec3(0.0f, height * 0.5f, 0.0f);
        vertices[base].normal = side_normal;
        vertices[base + 1u].normal = side_normal;
        vertices[base + 2u].normal = side_normal;
        vertices[base].uv = (M3D_Vec2){(float)i / (float)segments, 0.0f};
        vertices[base + 1u].uv = (M3D_Vec2){(float)(i + 1u) / (float)segments, 0.0f};
        vertices[base + 2u].uv = (M3D_Vec2){((float)i + 0.5f) / (float)segments, 1.0f};
        vertices[base].color = (M3D_Vec4){1, 1, 1, 1};
        vertices[base + 1u].color = vertices[base].color;
        vertices[base + 2u].color = vertices[base].color;
        indices[cursor++] = base;
        indices[cursor++] = base + 2u;
        indices[cursor++] = base + 1u;
    }
    vertices[base_center].position = m3d_vec3(0, -height * 0.5f, 0);
    vertices[base_center].normal = m3d_vec3(0, -1, 0);
    vertices[base_center].color = (M3D_Vec4){1, 1, 1, 1};
    for (i = 0; i < segments; ++i) {
        float angle = 2.0f * M3D_SHAPE_PI * (float)i / (float)segments;
        vertices[base_ring + i].position = m3d_vec3(cosf(angle) * radius,
                                                     -height * 0.5f,
                                                     sinf(angle) * radius);
        vertices[base_ring + i].normal = m3d_vec3(0, -1, 0);
        vertices[base_ring + i].uv = (M3D_Vec2){0.5f + 0.5f * cosf(angle),
                                                 0.5f + 0.5f * sinf(angle)};
        vertices[base_ring + i].color = (M3D_Vec4){1, 1, 1, 1};
    }
    for (i = 0; i < segments; ++i) {
        uint32_t next = (i + 1u) % segments;
        indices[cursor++] = base_center;
        indices[cursor++] = base_ring + i;
        indices[cursor++] = base_ring + next;
    }
    status = m3d_mesh_create(vertices, vertex_count, indices, index_count, out_mesh);
    free(vertices);
    free(indices);
    return status;
}

M3D_Status m3d_mesh_create_torus(float major_radius,
                                 float minor_radius,
                                 uint32_t major_segments,
                                 uint32_t minor_segments,
                                 M3D_Mesh **out_mesh) {
    M3D_Vertex *vertices;
    uint32_t *indices;
    uint32_t vertex_count, index_count, y, x, cursor = 0;
    M3D_Status status;
    if (!out_mesh)
        return M3D_ERROR_INVALID_ARGUMENT;
    *out_mesh = NULL;
    if (!valid_shape_value(major_radius) || !valid_shape_value(minor_radius) ||
        major_radius <= 0.0f || minor_radius <= 0.0f || minor_radius >= major_radius ||
        major_segments < 3u || minor_segments < 3u || major_segments > 1024u ||
        minor_segments > 256u)
        return M3D_ERROR_INVALID_ARGUMENT;
    if ((uint64_t)(major_segments + 1u) * (minor_segments + 1u) > M3D_SHAPE_MAX_ITEMS ||
        (uint64_t)major_segments * minor_segments * 6u > M3D_SHAPE_MAX_ITEMS)
        return M3D_ERROR_OUT_OF_RANGE;
    vertex_count = (major_segments + 1u) * (minor_segments + 1u);
    index_count = major_segments * minor_segments * 6u;
    vertices = (M3D_Vertex *)calloc(vertex_count, sizeof(*vertices));
    indices = (uint32_t *)malloc((size_t)index_count * sizeof(*indices));
    if (!vertices || !indices) {
        free(vertices);
        free(indices);
        return M3D_ERROR_OUT_OF_MEMORY;
    }
    for (y = 0; y <= major_segments; ++y) {
        float u = (float)y / (float)major_segments;
        float theta = 2.0f * M3D_SHAPE_PI * u;
        float ct = cosf(theta), st = sinf(theta);
        for (x = 0; x <= minor_segments; ++x) {
            float v = (float)x / (float)minor_segments;
            float phi = 2.0f * M3D_SHAPE_PI * v;
            float cp = cosf(phi), sp = sinf(phi);
            uint32_t index = y * (minor_segments + 1u) + x;
            M3D_Vertex *vertex = &vertices[index];
            vertex->position = m3d_vec3((major_radius + minor_radius * cp) * ct,
                                        minor_radius * sp,
                                        (major_radius + minor_radius * cp) * st);
            vertex->normal = m3d_vec3(cp * ct, sp, cp * st);
            vertex->uv = (M3D_Vec2){u, v};
            vertex->color = (M3D_Vec4){1, 1, 1, 1};
        }
    }
    for (y = 0; y < major_segments; ++y)
        for (x = 0; x < minor_segments; ++x) {
            uint32_t a = y * (minor_segments + 1u) + x;
            uint32_t b = a + minor_segments + 1u;
            indices[cursor++] = a;
            indices[cursor++] = a + 1u;
            indices[cursor++] = b;
            indices[cursor++] = a + 1u;
            indices[cursor++] = b + 1u;
            indices[cursor++] = b;
        }
    status = m3d_mesh_create(vertices, vertex_count, indices, index_count, out_mesh);
    free(vertices);
    free(indices);
    return status;
}
