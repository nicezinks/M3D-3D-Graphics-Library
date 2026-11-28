#include "m3d.hpp"

#include <cstdint>
#include <cstdio>
#include <vector>

static bool check_status(M3D_Status status, const char *operation) {
    if (status == M3D_OK)
        return true;
    std::fprintf(stderr, "%s failed: %s (%s)\n", operation, m3d_status_string(status), m3d_get_last_error());
    return false;
}

static M3D_Transform make_transform(float x, float y, float z, float rx, float ry, float rz) {
    M3D_Transform transform;
    m3d_transform_identity(&transform);
    transform.position = m3d_vec3(x, y, z);
    transform.rotation = m3d_vec3(rx, ry, rz);
    return transform;
}

int main(int argc, char **argv) {
    const char *output = argc > 1 ? argv[1] : "m3d_cpp_demo.bmp";
    M3D_Mesh *floor_raw = nullptr;
    M3D_Mesh *sphere_raw = nullptr;
    M3D_Mesh *torus_raw = nullptr;
    M3D_Texture *albedo_raw = nullptr;
    M3D_Scene *scene_raw = nullptr;
    M3D_Renderer *renderer_raw = nullptr;
    m3d::Mesh floor_mesh;
    m3d::Mesh sphere_mesh;
    m3d::Mesh torus_mesh;
    m3d::Texture albedo;
    m3d::Scene scene;
    m3d::Renderer renderer;
    std::vector<std::uint32_t> checker(64);
    M3D_Material floor_material, sphere_material, torus_material;
    M3D_Transform floor_transform, sphere_transform, torus_transform;
    M3D_RendererDesc renderer_desc = {960u, 540u, M3D_COLOR_RGB(20, 25, 34), 1, 1, 1, 0};
    M3D_Camera camera;
    M3D_PointLight point_light = {{-2.0f, 3.0f, 2.5f}, {0.36f, 0.62f, 1.0f}, 36.0f, 7.0f};
    M3D_Mat4 light_view, light_projection;
    M3D_RendererStats stats;
    unsigned x, y;
    int result = 1;

    for (y = 0; y < 8; ++y) {
        for (x = 0; x < 8; ++x) {
            checker[y * 8u + x] = ((x + y) & 1u)
                                      ? M3D_COLOR_RGB(156, 164, 177)
                                      : M3D_COLOR_RGB(72, 86, 106);
        }
    }

    if (!check_status(m3d_mesh_create_plane(11.0f, 11.0f, 10u, 10u, &floor_raw), "create floor") ||
        !check_status(m3d_mesh_create_sphere(0.95f, 24u, 40u, &sphere_raw), "create sphere") ||
        !check_status(m3d_mesh_create_torus(0.64f, 0.2f, 40u, 16u, &torus_raw), "create torus"))
        goto cleanup;
    floor_mesh.reset(floor_raw);
    floor_raw = nullptr;
    sphere_mesh.reset(sphere_raw);
    sphere_raw = nullptr;
    torus_mesh.reset(torus_raw);
    torus_raw = nullptr;

    if (!check_status(m3d_texture_create(8u, 8u, checker.data(), &albedo_raw), "create albedo") ||
        !check_status(m3d_scene_create(&scene_raw), "create scene") ||
        !check_status(m3d_renderer_create(&renderer_desc, &renderer_raw), "create renderer"))
        goto cleanup;
    albedo.reset(albedo_raw);
    albedo_raw = nullptr;
    scene.reset(scene_raw);
    scene_raw = nullptr;
    renderer.reset(renderer_raw);
    renderer_raw = nullptr;

    m3d_material_init(&floor_material);
    floor_material.base_color = M3D_Vec4{0.9f, 0.94f, 1.0f, 1.0f};
    floor_material.roughness = 0.9f;
    floor_material.diffuse_map = albedo.get();

    m3d_material_init(&sphere_material);
    sphere_material.base_color = M3D_Vec4{0.72f, 0.18f, 0.1f, 1.0f};
    sphere_material.roughness = 0.23f;
    sphere_material.metallic = 0.68f;
    sphere_material.clearcoat = 0.25f;

    m3d_material_init(&torus_material);
    torus_material.base_color = M3D_Vec4{0.2f, 0.52f, 0.76f, 1.0f};
    torus_material.roughness = 0.34f;
    torus_material.metallic = 0.6f;
    torus_material.sheen = 0.18f;

    floor_transform = make_transform(0.0f, -0.06f, 0.0f, 0.0f, 0.0f, 0.0f);
    sphere_transform = make_transform(-1.15f, 0.94f, 0.0f, 0.0f, 0.25f, 0.0f);
    torus_transform = make_transform(1.15f, 0.95f, 0.0f, 1.5707963f, -0.25f, 0.0f);

    {
        M3D_ObjectId id;
        if (!check_status(m3d_scene_add(scene.get(), "ground", floor_mesh.get(), &floor_transform, &floor_material, &id), "add ground") ||
            !check_status(m3d_scene_add(scene.get(), "metal sphere", sphere_mesh.get(), &sphere_transform, &sphere_material, &id), "add sphere") ||
            !check_status(m3d_scene_add(scene.get(), "blue torus", torus_mesh.get(), &torus_transform, &torus_material, &id), "add torus"))
            goto cleanup;
    }

    if (!check_status(m3d_camera_init(&camera, 960.0f / 540.0f), "camera init") ||
        !check_status(m3d_camera_look_at(&camera,
                                        m3d_vec3(5.2f, 3.8f, 7.2f),
                                        m3d_vec3(0.0f, 0.75f, 0.0f),
                                        m3d_vec3(0.0f, 1.0f, 0.0f)),
                      "camera look at") ||
        !check_status(m3d_camera_set_perspective(&camera, 0.9599311f, 960.0f / 540.0f, 0.1f, 35.0f),
                      "camera projection") ||
        !check_status(m3d_renderer_set_shading_mode(renderer.get(), M3D_SHADE_PBR), "set PBR") ||
        !check_status(m3d_renderer_set_texture_filter(renderer.get(), M3D_FILTER_TRILINEAR), "set filtering") ||
        !check_status(m3d_renderer_set_ambient_light(renderer.get(), 0.38f), "set ambient") ||
        !check_status(m3d_renderer_set_directional_light(renderer.get(), m3d_vec3(-0.4f, -1.0f, -0.3f), 2.4f),
                      "set directional light") ||
        !check_status(m3d_renderer_set_point_light(renderer.get(), 0u, &point_light), "set point light") ||
        !check_status(m3d_mat4_look_at(m3d_vec3(-4.0f, 6.2f, 4.8f),
                                      m3d_vec3(0.0f, 0.0f, 0.0f),
                                      m3d_vec3(0.0f, 1.0f, 0.0f),
                                      &light_view),
                      "light view") ||
        !check_status(m3d_mat4_perspective(1.4f, 1.0f, 0.1f, 28.0f, &light_projection),
                      "light projection"))
        goto cleanup;

    {
        const M3D_Mat4 light_vp = m3d_mat4_multiply(light_projection, light_view);
        if (!check_status(m3d_renderer_shadow_begin(renderer.get(), light_vp, 512u), "begin shadow pass") ||
            !check_status(m3d_renderer_shadow_draw_mesh(renderer.get(), floor_mesh.get(), &floor_transform), "ground shadow") ||
            !check_status(m3d_renderer_shadow_draw_mesh(renderer.get(), sphere_mesh.get(), &sphere_transform), "sphere shadow") ||
            !check_status(m3d_renderer_shadow_draw_mesh(renderer.get(), torus_mesh.get(), &torus_transform), "torus shadow") ||
            !check_status(m3d_renderer_shadow_end(renderer.get()), "end shadow pass"))
            goto cleanup;
    }

    if (!check_status(m3d_renderer_begin_frame(renderer.get(), M3D_COLOR_RGB(20, 25, 34)), "begin frame") ||
        !check_status(m3d_renderer_draw_scene(renderer.get(), scene.get(), &camera), "draw scene") ||
        !check_status(m3d_renderer_draw_rect_2d(renderer.get(), 16, 16, 346u, 44u, M3D_COLOR_ARGB(220, 8, 12, 18), 1),
                      "draw HUD panel") ||
        !check_status(m3d_renderer_draw_text(renderer.get(), 28, 28, "M3D 0.1.5  C++ RAII DEMO", M3D_COLOR_RGB(240, 244, 250), 2u),
                      "draw HUD text") ||
        !check_status(m3d_renderer_end_frame(renderer.get()), "end frame") ||
        !check_status(m3d_renderer_save_bmp(renderer.get(), output), "save bitmap") ||
        !check_status(m3d_renderer_get_stats(renderer.get(), &stats), "get renderer stats"))
        goto cleanup;

    std::printf("M3D C++ demo finished.\n");
    std::printf("Rendered 3 meshes at 960x540 through the C++ RAII wrappers.\n");
    std::printf("Used CPU PBR shading, a checker albedo map, one directional light and one point light.\n");
    std::printf("Rendered a 512x512 shadow map and a 2D text overlay.\n");
    std::printf("Frame stats: %llu triangles drawn and %llu pixels written.\n",
                static_cast<unsigned long long>(stats.triangles_drawn),
                static_cast<unsigned long long>(stats.pixels_written));
    std::printf("Output: %s\n", output);
    result = 0;

cleanup:
    if (scene_raw)
        m3d_scene_destroy(scene_raw);
    if (renderer_raw)
        m3d_renderer_destroy(renderer_raw);
    if (albedo_raw)
        m3d_texture_destroy(albedo_raw);
    if (torus_raw)
        m3d_mesh_destroy(torus_raw);
    if (sphere_raw)
        m3d_mesh_destroy(sphere_raw);
    if (floor_raw)
        m3d_mesh_destroy(floor_raw);
    return result;
}
