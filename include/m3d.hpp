#ifndef M3D_HPP
#define M3D_HPP
#include "m3d.h"
#include <utility>

namespace m3d {
class Mesh {
    M3D_Mesh *p_ = nullptr;

  public:
    Mesh() noexcept = default;
    explicit Mesh(M3D_Mesh *p) noexcept : p_(p) {
    }
    ~Mesh() {
        reset();
    }
    Mesh(const Mesh &) = delete;
    Mesh &operator=(const Mesh &) = delete;
    Mesh(Mesh &&o) noexcept : p_(o.p_) {
        o.p_ = nullptr;
    }
    Mesh &operator=(Mesh &&o) noexcept {
        if (this != &o) {
            reset();
            p_ = o.p_;
            o.p_ = nullptr;
        }
        return *this;
    }
    M3D_Mesh *get() noexcept {
        return p_;
    }
    const M3D_Mesh *get() const noexcept {
        return p_;
    }
    explicit operator bool() const noexcept {
        return p_ != nullptr;
    }
    M3D_Mesh *release() noexcept {
        M3D_Mesh *p = p_;
        p_ = nullptr;
        return p;
    }
    void reset(M3D_Mesh *p = nullptr) noexcept {
        if (p_ != p) {
            if (p_)
                m3d_mesh_destroy(p_);
            p_ = p;
        }
    }
};
class Texture {
    M3D_Texture *p_ = nullptr;

  public:
    Texture() noexcept = default;
    explicit Texture(M3D_Texture *p) noexcept : p_(p) {
    }
    ~Texture() {
        reset();
    }
    Texture(const Texture &) = delete;
    Texture &operator=(const Texture &) = delete;
    Texture(Texture &&o) noexcept : p_(o.p_) {
        o.p_ = nullptr;
    }
    Texture &operator=(Texture &&o) noexcept {
        if (this != &o) {
            reset();
            p_ = o.p_;
            o.p_ = nullptr;
        }
        return *this;
    }
    M3D_Texture *get() noexcept {
        return p_;
    }
    const M3D_Texture *get() const noexcept {
        return p_;
    }
    explicit operator bool() const noexcept {
        return p_ != nullptr;
    }
    M3D_Texture *release() noexcept {
        M3D_Texture *p = p_;
        p_ = nullptr;
        return p;
    }
    void reset(M3D_Texture *p = nullptr) noexcept {
        if (p_ != p) {
            if (p_)
                m3d_texture_destroy(p_);
            p_ = p;
        }
    }
};
class Renderer {
    M3D_Renderer *p_ = nullptr;

  public:
    Renderer() noexcept = default;
    explicit Renderer(M3D_Renderer *p) noexcept : p_(p) {
    }
    ~Renderer() {
        reset();
    }
    Renderer(const Renderer &) = delete;
    Renderer &operator=(const Renderer &) = delete;
    Renderer(Renderer &&o) noexcept : p_(o.p_) {
        o.p_ = nullptr;
    }
    Renderer &operator=(Renderer &&o) noexcept {
        if (this != &o) {
            reset();
            p_ = o.p_;
            o.p_ = nullptr;
        }
        return *this;
    }
    M3D_Renderer *get() noexcept {
        return p_;
    }
    const M3D_Renderer *get() const noexcept {
        return p_;
    }
    explicit operator bool() const noexcept {
        return p_ != nullptr;
    }
    M3D_Renderer *release() noexcept {
        M3D_Renderer *p = p_;
        p_ = nullptr;
        return p;
    }
    void reset(M3D_Renderer *p = nullptr) noexcept {
        if (p_ != p) {
            if (p_)
                m3d_renderer_destroy(p_);
            p_ = p;
        }
    }
};
class Scene {
    M3D_Scene *p_ = nullptr;

  public:
    Scene() noexcept = default;
    explicit Scene(M3D_Scene *p) noexcept : p_(p) {
    }
    ~Scene() {
        reset();
    }
    Scene(const Scene &) = delete;
    Scene &operator=(const Scene &) = delete;
    Scene(Scene &&o) noexcept : p_(o.p_) {
        o.p_ = nullptr;
    }
    Scene &operator=(Scene &&o) noexcept {
        if (this != &o) {
            reset();
            p_ = o.p_;
            o.p_ = nullptr;
        }
        return *this;
    }
    M3D_Scene *get() noexcept {
        return p_;
    }
    const M3D_Scene *get() const noexcept {
        return p_;
    }
    explicit operator bool() const noexcept {
        return p_ != nullptr;
    }
    M3D_Scene *release() noexcept {
        M3D_Scene *p = p_;
        p_ = nullptr;
        return p;
    }
    void reset(M3D_Scene *p = nullptr) noexcept {
        if (p_ != p) {
            if (p_)
                m3d_scene_destroy(p_);
            p_ = p;
        }
    }
};
}
#endif
