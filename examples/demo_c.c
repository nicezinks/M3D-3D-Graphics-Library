#include "m3d.h"

#include <stdio.h>
#include <stdlib.h>

static int check_status(M3D_Status status, const char *operation) {
    if (status == M3D_OK)
        return 1;
    fprintf(stderr, "%s failed: %s (%s)\n", operation, m3d_status_string(status), m3d_get_last_error());
    return 0;
}

static M3D_Transform make_transform(float x, float y, float z, float rx, float ry, float rz) {
    M3D_Transform transform;
    m3d_transform_identity(&transform);
    transform.position = m3d_vec3(x, y, z);
    transform.rotation = m3d_vec3(rx, ry, rz);
    return transform;
}

static int add_object(M3D_Scene *scene,
                      const char *name,
                      const M3D_Mesh *mesh,
                      const M3D_Transform *transform,
                      const M3D_Material *material) {
    M3D_ObjectId id;
    return check_status(m3d_scene_add(scene, name, mesh, transform, material, &id), "m3d_scene_add");
}

int main(int argc, char **argv) {
    const char *output = argc > 1 ? argv[1] : "m3d_c_demo.bmp";
    M3D_Mesh *floor_mesh = NULL;
    M3D_Mesh *cube_mesh = NULL;
    M3D_Mesh *sphere_mesh = NULL;
    M3D_Mesh *torus_mesh = NULL;
    M3D_Texture *albedo = NULL;
    M3D_Texture *normal = NULL;
    M3D_Scene *scene = NULL;
    M3D_Renderer *renderer = NULL;
    M3D_Camera camera;
    M3D_Mat4 light_view, light_projection, light_view_projection;
    M3D_RendererDesc renderer_desc = {960u, 540u, M3D_COLOR_RGB(18, 23, 32), 1, 1, 1, 0};
    M3D_PointLight point_light = {{2.0f, 3.1f, 2.2f}, {1.0f, 0.68f, 0.38f}, 42.0f, 8.0f};
    M3D_Material floor_material, cube_material, sphere_material, torus_material;
    M3D_Transform floor_transform, cube_transform, sphere_transform, torus_transform;
    uint32_t checker[64];
    uint32_t normal_pixels[16];
    M3D_RendererStats stats;
    unsigned x, y;
    int result = 1;

    for (y = 0; y < 8; ++y) {
        for (x = 0; x < 8; ++x) {
            uint32_t color = ((x / 2u) + (y / 2u)) % 2u
                                 ? M3D_COLOR_RGB(148, 158, 170)
                                 : M3D_COLOR_RGB(92, 105, 121);
            checker[y * 8u + x] = color;
        }
    }
    for (x = 0; x < 16; ++x)
        normal_pixels[x] = M3D_COLOR_RGB(128, 128, 255);

    if (!check_status(m3d_mesh_create_plane(12.0f, 12.0f, 12u, 12u, &floor_mesh), "create floor") ||
        !check_status(m3d_mesh_create_cube(1.45f, &cube_mesh), "create cube") ||
        !check_status(m3d_mesh_create_sphere(0.78f, 20u, 36u, &sphere_mesh), "create sphere") ||
        !check_status(m3d_mesh_create_torus(0.58f, 0.18f, 40u, 16u, &torus_mesh), "create torus"))
        goto cleanup;

    if (!check_status(m3d_texture_create(8u, 8u, checker, &albedo), "create albedo texture") ||
        !check_status(m3d_texture_create_linear(4u, 4u, normal_pixels, &normal), "create normal texture"))
        goto cleanup;

    m3d_material_init(&floor_material);
    floor_material.base_color = (M3D_Vec4){0.92f, 0.95f, 1.0f, 1.0f};
    floor_material.roughness = 0.88f;
    floor_material.diffuse_map = albedo;
    floor_material.normal_map = normal;

    m3d_material_init(&cube_material);
    cube_material.base_color = (M3D_Vec4){0.76f, 0.19f, 0.12f, 1.0f};
    cube_material.roughness = 0.42f;
    cube_material.metallic = 0.08f;

    m3d_material_init(&sphere_material);
    sphere_material.base_color = (M3D_Vec4){0.14f, 0.48f, 0.78f, 1.0f};
    sphere_material.roughness = 0.2f;
    sphere_material.metallic = 0.82f;
    sphere_material.clearcoat = 0.28f;

    m3d_material_init(&torus_material);
    torus_material.base_color = (M3D_Vec4){0.84f, 0.56f, 0.18f, 1.0f};
    torus_material.roughness = 0.28f;
    torus_material.metallic = 0.72f;
    torus_material.sheen = 0.12f;

    floor_transform = make_transform(0.0f, -0.08f, 0.0f, 0.0f, 0.0f, 0.0f);
    cube_transform = make_transform(-1.75f, 0.78f, 0.0f, 0.12f, 0.42f, 0.0f);
    sphere_transform = make_transform(0.0f, 0.8f, 0.0f, 0.0f, 0.0f, 0.0f);
    torus_transform = make_transform(1.8f, 0.85f, 0.0f, 1.5707963f, 0.2f, 0.0f);

    if (!check_status(m3d_scene_create(&scene), "create scene") ||
        !add_object(scene, "ground", floor_mesh, &floor_transform, &floor_material) ||
        !add_object(scene, "red cube", cube_mesh, &cube_transform, &cube_material) ||
        !add_object(scene, "metal sphere", sphere_mesh, &sphere_transform, &sphere_material) ||
        !add_object(scene, "brass torus", torus_mesh, &torus_transform, &torus_material))
        goto cleanup;

    if (!check_status(m3d_camera_init(&camera, 960.0f / 540.0f), "camera init") ||
        !check_status(m3d_camera_look_at(&camera,
                                        m3d_vec3(6.0f, 4.5f, 8.5f),
                                        m3d_vec3(0.0f, 0.65f, 0.0f),
                                        m3d_vec3(0.0f, 1.0f, 0.0f)),
                      "camera look at") ||
        !check_status(m3d_camera_set_perspective(&camera, 0.9599311f, 960.0f / 540.0f, 0.1f, 40.0f),
                      "camera projection") ||
        !check_status(m3d_renderer_create(&renderer_desc, &renderer), "create renderer"))
        goto cleanup;

    if (!check_status(m3d_renderer_set_shading_mode(renderer, M3D_SHADE_PBR), "set PBR") ||
        !check_status(m3d_renderer_set_texture_filter(renderer, M3D_FILTER_TRILINEAR), "set filtering") ||
        !check_status(m3d_renderer_set_ambient_light(renderer, 0.42f), "set ambient light") ||
        !check_status(m3d_renderer_set_directional_light(renderer, m3d_vec3(-0.45f, -1.0f, -0.35f), 2.6f),
                      "set directional light") ||
        !check_status(m3d_renderer_set_point_light(renderer, 0u, &point_light), "set point light"))
        goto cleanup;

    if (!check_status(m3d_mat4_look_at(m3d_vec3(-4.5f, 7.0f, 5.5f),
                                      m3d_vec3(0.0f, 0.0f, 0.0f),
                                      m3d_vec3(0.0f, 1.0f, 0.0f),
                                      &light_view),
                      "light view") ||
        !check_status(m3d_mat4_perspective(1.35f, 1.0f, 0.1f, 30.0f, &light_projection),
                      "light projection"))
        goto cleanup;
    light_view_projection = m3d_mat4_multiply(light_projection, light_view);

    if (!check_status(m3d_renderer_shadow_begin(renderer, light_view_projection, 512u), "begin shadow pass") ||
        !check_status(m3d_renderer_shadow_draw_mesh(renderer, floor_mesh, &floor_transform), "ground shadow") ||
        !check_status(m3d_renderer_shadow_draw_mesh(renderer, cube_mesh, &cube_transform), "cube shadow") ||
        !check_status(m3d_renderer_shadow_draw_mesh(renderer, sphere_mesh, &sphere_transform), "sphere shadow") ||
        !check_status(m3d_renderer_shadow_draw_mesh(renderer, torus_mesh, &torus_transform), "torus shadow") ||
        !check_status(m3d_renderer_shadow_end(renderer), "finish shadow pass"))
        goto cleanup;

    if (!check_status(m3d_renderer_begin_frame(renderer, M3D_COLOR_RGB(18, 23, 32)), "begin frame") ||
        !check_status(m3d_renderer_draw_scene(renderer, scene, &camera), "draw scene") ||
        !check_status(m3d_renderer_draw_rect_2d(renderer, 14, 14, 314u, 42u, M3D_COLOR_ARGB(220, 8, 12, 18), 1),
                      "draw HUD panel") ||
        !check_status(m3d_renderer_draw_text(renderer, 26, 26, "M3D 0.1.5  CPU PBR DEMO", M3D_COLOR_RGB(238, 242, 248), 2u),
                      "draw HUD text") ||
        !check_status(m3d_renderer_draw_circle_2d(renderer, 924, 34, 9u, M3D_COLOR_RGB(240, 180, 72), 0),
                      "draw HUD marker") ||
        !check_status(m3d_renderer_end_frame(renderer), "end frame") ||
        !check_status(m3d_renderer_save_bmp(renderer, output), "save bitmap"))
        goto cleanup;

    if (!check_status(m3d_renderer_get_stats(renderer, &stats), "get renderer stats"))
        goto cleanup;

    printf("M3D C demo finished.\n");
    printf("Rendered 4 meshes at 960x540 with CPU PBR shading.\n");
    printf("Applied a checker albedo map and a tangent-space normal map.\n");
    printf("Used one directional light and one point light.\n");
    printf("Rendered a 512x512 directional shadow map and a 2D HUD.\n");
    printf("Frame stats: %llu triangles drawn and %llu pixels written.\n",
           (unsigned long long)stats.triangles_drawn,
           (unsigned long long)stats.pixels_written);
    printf("Output: %s\n", output);
    result = 0;

cleanup:
    if (scene)
        m3d_scene_destroy(scene);
    if (renderer)
        m3d_renderer_destroy(renderer);
    if (normal)
        m3d_texture_destroy(normal);
    if (albedo)
        m3d_texture_destroy(albedo);
    if (torus_mesh)
        m3d_mesh_destroy(torus_mesh);
    if (sphere_mesh)
        m3d_mesh_destroy(sphere_mesh);
    if (cube_mesh)
        m3d_mesh_destroy(cube_mesh);
    if (floor_mesh)
        m3d_mesh_destroy(floor_mesh);
    return result;
}
