#include "m3d.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define M3D_OBJ_MAX_FILE_BYTES (128u * 1024u * 1024u)
#define M3D_OBJ_MAX_ITEMS 4000000u
#define M3D_OBJ_LINE_CAPACITY 16384u

typedef struct ObjCorner {
    int position;
    int texcoord;
    int normal;
} ObjCorner;

typedef struct ObjData {
    M3D_Vec3 *positions;
    M3D_Vec2 *texcoords;
    M3D_Vec3 *normals;
    M3D_Vertex *vertices;
    uint32_t *indices;
    ObjCorner *face;
    size_t position_count;
    size_t texcoord_count;
    size_t normal_count;
    size_t vertex_count;
    size_t index_count;
    size_t face_count;
    size_t position_capacity;
    size_t texcoord_capacity;
    size_t normal_capacity;
    size_t vertex_capacity;
    size_t index_capacity;
    size_t face_capacity;
} ObjData;

static M3D_Status obj_error(M3D_Status status, const char *message) {
    m3d_set_last_error(message);
    return status;
}

static int obj_reserve(void **memory, size_t *capacity, size_t required, size_t item_size) {
    size_t next;
    void *resized;
    if (required <= *capacity)
        return 1;
    if (item_size == 0 || required > M3D_OBJ_MAX_ITEMS || required > SIZE_MAX / item_size)
        return 0;
    next = *capacity ? *capacity : 64u;
    while (next < required) {
        if (next > M3D_OBJ_MAX_ITEMS / 2u) {
            next = required;
            break;
        }
        next *= 2u;
    }
    if (next > SIZE_MAX / item_size)
        return 0;
    resized = realloc(*memory, next * item_size);
    if (!resized)
        return 0;
    *memory = resized;
    *capacity = next;
    return 1;
}

static char *obj_next_token(char **cursor) {
    char *start = *cursor;
    while (*start && isspace((unsigned char)*start))
        ++start;
    if (!*start || *start == '#') {
        *cursor = start + strlen(start);
        return NULL;
    }
    *cursor = start;
    while (**cursor && !isspace((unsigned char)**cursor) && **cursor != '#')
        ++*cursor;
    if (**cursor == '#')
        **cursor = '\0';
    else if (**cursor) {
        **cursor = '\0';
        ++*cursor;
    }
    return start;
}

static int obj_parse_float(const char *text, float *out_value) {
    char *end;
    float value;
    errno = 0;
    value = strtof(text, &end);
    if (end == text || *end != '\0' || errno == ERANGE || !isfinite(value))
        return 0;
    *out_value = value;
    return 1;
}

static int obj_parse_index(char **cursor, long *out_index) {
    char *end;
    long value;
    while (**cursor && isspace((unsigned char)**cursor))
        ++*cursor;
    errno = 0;
    value = strtol(*cursor, &end, 10);
    if (end == *cursor || errno == ERANGE || value == 0)
        return 0;
    *cursor = end;
    *out_index = value;
    return 1;
}

static int obj_resolve_index(long index, size_t count, int *out_index) {
    long resolved;
    if (index > 0)
        resolved = index - 1;
    else
        resolved = (long)count + index;
    if (resolved < 0 || (unsigned long)resolved >= count || resolved > INT32_MAX)
        return 0;
    *out_index = (int)resolved;
    return 1;
}

static int obj_parse_corner(char *token, const ObjData *data, ObjCorner *out_corner) {
    char *cursor = token;
    long position, texcoord = 0, normal = 0;
    int has_texcoord = 0, has_normal = 0;
    if (!obj_parse_index(&cursor, &position))
        return 0;
    if (*cursor == '/') {
        ++cursor;
        if (*cursor != '/') {
            if (!obj_parse_index(&cursor, &texcoord))
                return 0;
            has_texcoord = 1;
        }
        if (*cursor == '/') {
            ++cursor;
            if (!obj_parse_index(&cursor, &normal))
                return 0;
            has_normal = 1;
        }
    }
    if (*cursor != '\0')
        return 0;
    if (!obj_resolve_index(position, data->position_count, &out_corner->position))
        return 0;
    out_corner->texcoord = -1;
    out_corner->normal = -1;
    if (has_texcoord &&
        !obj_resolve_index(texcoord, data->texcoord_count, &out_corner->texcoord))
        return 0;
    if (has_normal && !obj_resolve_index(normal, data->normal_count, &out_corner->normal))
        return 0;
    return 1;
}

static M3D_Vec3 obj_face_normal(M3D_Vec3 a, M3D_Vec3 b, M3D_Vec3 c) {
    M3D_Vec3 ab = m3d_vec3_sub(b, a);
    M3D_Vec3 ac = m3d_vec3_sub(c, a);
    M3D_Vec3 normal = m3d_vec3_cross(ab, ac);
    if (m3d_vec3_normalize(normal, &normal) != M3D_OK)
        normal = m3d_vec3(0.0f, 1.0f, 0.0f);
    return normal;
}

static int obj_append_triangle(ObjData *data, const ObjCorner *a, const ObjCorner *b,
                               const ObjCorner *c) {
    const ObjCorner *corners[3] = {a, b, c};
    M3D_Vec3 face_normal = obj_face_normal(data->positions[a->position],
                                           data->positions[b->position],
                                           data->positions[c->position]);
    unsigned i;
    if (data->vertex_count > M3D_OBJ_MAX_ITEMS - 3u ||
        data->index_count > M3D_OBJ_MAX_ITEMS - 3u)
        return 0;
    if (!obj_reserve((void **)&data->vertices, &data->vertex_capacity,
                     data->vertex_count + 3u, sizeof(*data->vertices)) ||
        !obj_reserve((void **)&data->indices, &data->index_capacity,
                     data->index_count + 3u, sizeof(*data->indices)))
        return 0;
    for (i = 0; i < 3u; ++i) {
        const ObjCorner *corner = corners[i];
        M3D_Vertex vertex;
        vertex.position = data->positions[corner->position];
        vertex.normal = corner->normal >= 0 ? data->normals[corner->normal] : face_normal;
        vertex.uv = corner->texcoord >= 0 ? data->texcoords[corner->texcoord] : (M3D_Vec2){0, 0};
        vertex.color = (M3D_Vec4){1, 1, 1, 1};
        data->vertices[data->vertex_count] = vertex;
        data->indices[data->index_count] = (uint32_t)data->vertex_count;
        data->vertex_count++;
        data->index_count++;
    }
    return 1;
}

static void obj_free(ObjData *data) {
    free(data->positions);
    free(data->texcoords);
    free(data->normals);
    free(data->vertices);
    free(data->indices);
    free(data->face);
    memset(data, 0, sizeof(*data));
}

M3D_Status m3d_mesh_load_obj(const char *path, M3D_Mesh **out_mesh) {
    FILE *file;
    long file_size;
    char line[M3D_OBJ_LINE_CAPACITY];
    ObjData data = {0};
    M3D_Status status = M3D_ERROR_CORRUPT_DATA;
    if (!out_mesh)
        return obj_error(M3D_ERROR_INVALID_ARGUMENT, "mesh_load_obj: output pointer is required");
    *out_mesh = NULL;
    if (!path || !path[0])
        return obj_error(M3D_ERROR_INVALID_ARGUMENT, "mesh_load_obj: path is required");
    file = fopen(path, "rb");
    if (!file)
        return obj_error(M3D_ERROR_IO, "mesh_load_obj: could not open OBJ file");
    if (fseek(file, 0, SEEK_END) != 0 || (file_size = ftell(file)) < 0 ||
        (unsigned long)file_size > M3D_OBJ_MAX_FILE_BYTES || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return obj_error(M3D_ERROR_OUT_OF_RANGE, "mesh_load_obj: file exceeds the 128 MB limit");
    }
    while (fgets(line, sizeof(line), file)) {
        char *cursor = line;
        char *kind;
        size_t length;
        length = strlen(line);
        if (length == sizeof(line) - 1u && line[length - 1u] != '\n' && !feof(file)) {
            status = obj_error(M3D_ERROR_OUT_OF_RANGE, "mesh_load_obj: line exceeds 16 KB");
            goto done;
        }
        kind = obj_next_token(&cursor);
        if (!kind)
            continue;
        if (strcmp(kind, "v") == 0) {
            char *sx = obj_next_token(&cursor);
            char *sy = obj_next_token(&cursor);
            char *sz = obj_next_token(&cursor);
            M3D_Vec3 position;
            if (!sx || !sy || !sz || !obj_parse_float(sx, &position.x) ||
                !obj_parse_float(sy, &position.y) || !obj_parse_float(sz, &position.z)) {
                status = obj_error(M3D_ERROR_CORRUPT_DATA, "mesh_load_obj: invalid vertex position");
                goto done;
            }
            if (!obj_reserve((void **)&data.positions, &data.position_capacity,
                             data.position_count + 1u, sizeof(*data.positions))) {
                status = obj_error(M3D_ERROR_OUT_OF_MEMORY, "mesh_load_obj: position allocation failed");
                goto done;
            }
            data.positions[data.position_count++] = position;
        } else if (strcmp(kind, "vt") == 0) {
            char *su = obj_next_token(&cursor);
            char *sv = obj_next_token(&cursor);
            M3D_Vec2 uv;
            if (!su || !sv || !obj_parse_float(su, &uv.x) || !obj_parse_float(sv, &uv.y)) {
                status = obj_error(M3D_ERROR_CORRUPT_DATA, "mesh_load_obj: invalid texture coordinate");
                goto done;
            }
            if (!obj_reserve((void **)&data.texcoords, &data.texcoord_capacity,
                             data.texcoord_count + 1u, sizeof(*data.texcoords))) {
                status = obj_error(M3D_ERROR_OUT_OF_MEMORY, "mesh_load_obj: UV allocation failed");
                goto done;
            }
            data.texcoords[data.texcoord_count++] = uv;
        } else if (strcmp(kind, "vn") == 0) {
            char *sx = obj_next_token(&cursor);
            char *sy = obj_next_token(&cursor);
            char *sz = obj_next_token(&cursor);
            M3D_Vec3 normal;
            if (!sx || !sy || !sz || !obj_parse_float(sx, &normal.x) ||
                !obj_parse_float(sy, &normal.y) || !obj_parse_float(sz, &normal.z)) {
                status = obj_error(M3D_ERROR_CORRUPT_DATA, "mesh_load_obj: invalid vertex normal");
                goto done;
            }
            if (m3d_vec3_normalize(normal, &normal) != M3D_OK) {
                status = obj_error(M3D_ERROR_CORRUPT_DATA, "mesh_load_obj: zero length normal");
                goto done;
            }
            if (!obj_reserve((void **)&data.normals, &data.normal_capacity,
                             data.normal_count + 1u, sizeof(*data.normals))) {
                status = obj_error(M3D_ERROR_OUT_OF_MEMORY, "mesh_load_obj: normal allocation failed");
                goto done;
            }
            data.normals[data.normal_count++] = normal;
        } else if (strcmp(kind, "f") == 0) {
            char *token;
            size_t count = 0;
            while ((token = obj_next_token(&cursor)) != NULL) {
                ObjCorner corner;
                if (!obj_parse_corner(token, &data, &corner)) {
                    status = obj_error(M3D_ERROR_CORRUPT_DATA, "mesh_load_obj: invalid face index");
                    goto done;
                }
                if (!obj_reserve((void **)&data.face, &data.face_capacity,
                                 count + 1u, sizeof(*data.face))) {
                    status = obj_error(M3D_ERROR_OUT_OF_MEMORY, "mesh_load_obj: face allocation failed");
                    goto done;
                }
                data.face[count++] = corner;
                if (count > 4096u) {
                    status = obj_error(M3D_ERROR_OUT_OF_RANGE, "mesh_load_obj: face has too many corners");
                    goto done;
                }
            }
            if (count < 3u) {
                status = obj_error(M3D_ERROR_CORRUPT_DATA, "mesh_load_obj: face must have at least 3 corners");
                goto done;
            }
            {
                size_t i;
                for (i = 1u; i + 1u < count; ++i) {
                    if (!obj_append_triangle(&data, &data.face[0], &data.face[i], &data.face[i + 1u])) {
                        status = obj_error(M3D_ERROR_OUT_OF_MEMORY, "mesh_load_obj: triangle allocation failed");
                        goto done;
                    }
                }
            }
            data.face_count++;
        }
    }
    if (ferror(file)) {
        status = obj_error(M3D_ERROR_IO, "mesh_load_obj: failed while reading OBJ file");
        goto done;
    }
    if (data.vertex_count < 3u || data.index_count < 3u || data.face_count == 0u) {
        status = obj_error(M3D_ERROR_CORRUPT_DATA, "mesh_load_obj: file does not contain triangle faces");
        goto done;
    }
    status = m3d_mesh_create(data.vertices, (uint32_t)data.vertex_count,
                             data.indices, (uint32_t)data.index_count, out_mesh);
    if (status != M3D_OK && !m3d_get_last_error()[0])
        status = obj_error(status, "mesh_load_obj: mesh creation failed");
    if (status == M3D_OK)
        m3d_clear_error();

done:
    fclose(file);
    obj_free(&data);
    return status;
}
