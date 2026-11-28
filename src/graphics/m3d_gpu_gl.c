#include "m3d.h"
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned int M3D_GLuint;
typedef unsigned int M3D_GLenum;
typedef int M3D_GLint;
typedef int M3D_GLsizei;
typedef unsigned char M3D_GLboolean;
typedef char M3D_GLchar;
typedef float M3D_GLfloat;
typedef ptrdiff_t M3D_GLsizeiptr;

typedef M3D_GLuint (*PFNGLCREATESHADERPROC)(M3D_GLenum);
typedef void (*PFNGLSHADERSOURCEPROC)(M3D_GLuint, M3D_GLsizei, const M3D_GLchar *const *, const M3D_GLint *);
typedef void (*PFNGLCOMPILESHADERPROC)(M3D_GLuint);
typedef void (*PFNGLGETSHADERIVPROC)(M3D_GLuint, M3D_GLenum, M3D_GLint *);
typedef void (*PFNGLGETSHADERINFOLOGPROC)(M3D_GLuint, M3D_GLsizei, M3D_GLsizei *, M3D_GLchar *);
typedef void (*PFNGLDELETESHADERPROC)(M3D_GLuint);
typedef M3D_GLuint (*PFNGLCREATEPROGRAMPROC)(void);
typedef void (*PFNGLATTACHSHADERPROC)(M3D_GLuint, M3D_GLuint);
typedef void (*PFNGLLINKPROGRAMPROC)(M3D_GLuint);
typedef void (*PFNGLGETPROGRAMIVPROC)(M3D_GLuint, M3D_GLenum, M3D_GLint *);
typedef void (*PFNGLGETPROGRAMINFOLOGPROC)(M3D_GLuint, M3D_GLsizei, M3D_GLsizei *, M3D_GLchar *);
typedef void (*PFNGLDELETEPROGRAMPROC)(M3D_GLuint);
typedef void (*PFNGLUSEPROGRAMPROC)(M3D_GLuint);
typedef M3D_GLint (*PFNGLGETUNIFORMLOCATIONPROC)(M3D_GLuint, const M3D_GLchar *);
typedef void (*PFNGLUNIFORMMATRIX4FVPROC)(M3D_GLint, M3D_GLsizei, M3D_GLboolean, const M3D_GLfloat *);
typedef void (*PFNGLUNIFORMMATRIX3FVPROC)(M3D_GLint, M3D_GLsizei, M3D_GLboolean, const M3D_GLfloat *);
typedef void (*PFNGLUNIFORM3FPROC)(M3D_GLint, M3D_GLfloat, M3D_GLfloat, M3D_GLfloat);
typedef void (*PFNGLUNIFORM4FPROC)(M3D_GLint, M3D_GLfloat, M3D_GLfloat, M3D_GLfloat, M3D_GLfloat);
typedef void (*PFNGLUNIFORM1FPROC)(M3D_GLint, M3D_GLfloat);
typedef void (*PFNGLUNIFORM1IPROC)(M3D_GLint, M3D_GLint);
typedef void (*PFNGLUNIFORM4FVPROC)(M3D_GLint, M3D_GLsizei, const M3D_GLfloat *);
typedef void (*PFNGLGENVERTEXARRAYSPROC)(M3D_GLsizei, M3D_GLuint *);
typedef void (*PFNGLBINDVERTEXARRAYPROC)(M3D_GLuint);
typedef void (*PFNGLDELETEVERTEXARRAYSPROC)(M3D_GLsizei, const M3D_GLuint *);
typedef void (*PFNGLGENBUFFERSPROC)(M3D_GLsizei, M3D_GLuint *);
typedef void (*PFNGLBINDBUFFERPROC)(M3D_GLenum, M3D_GLuint);
typedef void (*PFNGLBUFFERDATAPROC)(M3D_GLenum, M3D_GLsizeiptr, const void *, M3D_GLenum);
typedef void (*PFNGLDELETEBUFFERSPROC)(M3D_GLsizei, const M3D_GLuint *);
typedef void (*PFNGLENABLEVERTEXATTRIBARRAYPROC)(M3D_GLuint);
typedef void (*PFNGLVERTEXATTRIBPOINTERPROC)(M3D_GLuint, M3D_GLint, M3D_GLenum, M3D_GLboolean, M3D_GLsizei, const void *);
typedef void (*PFNGLDRAWELEMENTSPROC)(M3D_GLenum, M3D_GLsizei, M3D_GLenum, const void *);
typedef void (*PFNGLVIEWPORTPROC)(M3D_GLint, M3D_GLint, M3D_GLsizei, M3D_GLsizei);
typedef void (*PFNGLCLEARCOLORPROC)(M3D_GLfloat, M3D_GLfloat, M3D_GLfloat, M3D_GLfloat);
typedef void (*PFNGLCLEARPROC)(M3D_GLenum);
typedef void (*PFNGLENABLEPROC)(M3D_GLenum);
typedef void (*PFNGLDISABLEPROC)(M3D_GLenum);
typedef void (*PFNGLDEPTHFUNCPROC)(M3D_GLenum);
typedef void (*PFNGLCULLFACEPROC)(M3D_GLenum);
typedef void (*PFNGLFRONTFACEPROC)(M3D_GLenum);
typedef void (*PFNGLBLENDFUNCPROC)(M3D_GLenum, M3D_GLenum);
typedef void (*PFNGLPOLYGONMODEPROC)(M3D_GLenum, M3D_GLenum);
typedef void (*PFNGLGETINTEGERVPROC)(M3D_GLenum, M3D_GLint *);
typedef void (*PFNGLGETFLOATVPROC)(M3D_GLenum, M3D_GLfloat *);
typedef void (*PFNGLGETBOOLEANVPROC)(M3D_GLenum, M3D_GLboolean *);
typedef M3D_GLboolean (*PFNGLISENABLEDPROC)(M3D_GLenum);
typedef void (*PFNGLCOLORMASKPROC)(M3D_GLboolean, M3D_GLboolean, M3D_GLboolean, M3D_GLboolean);
typedef void (*PFNGLDEPTHMASKPROC)(M3D_GLboolean);
typedef void (*PFNGLBLENDFUNCSEPARATEPROC)(M3D_GLenum, M3D_GLenum, M3D_GLenum, M3D_GLenum);
typedef void (*PFNGLCLEARDEPTHPROC)(double);
typedef void (*PFNGLGENTEXTURESPROC)(M3D_GLsizei, M3D_GLuint *);
typedef void (*PFNGLBINDTEXTUREPROC)(M3D_GLenum, M3D_GLuint);
typedef void (*PFNGLTEXIMAGE2DPROC)(M3D_GLenum, M3D_GLint, M3D_GLint, M3D_GLsizei, M3D_GLsizei, M3D_GLint, M3D_GLenum, M3D_GLenum, const void *);
typedef void (*PFNGLTEXPARAMETERIPROC)(M3D_GLenum, M3D_GLenum, M3D_GLint);
typedef void (*PFNGLGENERATEMIPMAPPROC)(M3D_GLenum);
typedef void (*PFNGLACTIVETEXTUREPROC)(M3D_GLenum);
typedef void (*PFNGLDELETETEXTURESPROC)(M3D_GLsizei, const M3D_GLuint *);
typedef void (*PFNGLPIXELSTOREIPROC)(M3D_GLenum, M3D_GLint);

typedef struct M3D_GLApi {
    PFNGLCREATESHADERPROC CreateShader;
    PFNGLSHADERSOURCEPROC ShaderSource;
    PFNGLCOMPILESHADERPROC CompileShader;
    PFNGLGETSHADERIVPROC GetShaderiv;
    PFNGLGETSHADERINFOLOGPROC GetShaderInfoLog;
    PFNGLDELETESHADERPROC DeleteShader;
    PFNGLCREATEPROGRAMPROC CreateProgram;
    PFNGLATTACHSHADERPROC AttachShader;
    PFNGLLINKPROGRAMPROC LinkProgram;
    PFNGLGETPROGRAMIVPROC GetProgramiv;
    PFNGLGETPROGRAMINFOLOGPROC GetProgramInfoLog;
    PFNGLDELETEPROGRAMPROC DeleteProgram;
    PFNGLUSEPROGRAMPROC UseProgram;
    PFNGLGETUNIFORMLOCATIONPROC GetUniformLocation;
    PFNGLUNIFORMMATRIX4FVPROC UniformMatrix4fv;
    PFNGLUNIFORMMATRIX3FVPROC UniformMatrix3fv;
    PFNGLUNIFORM3FPROC Uniform3f;
    PFNGLUNIFORM4FPROC Uniform4f;
    PFNGLUNIFORM1FPROC Uniform1f;
    PFNGLUNIFORM1IPROC Uniform1i;
    PFNGLUNIFORM4FVPROC Uniform4fv;
    PFNGLGENVERTEXARRAYSPROC GenVertexArrays;
    PFNGLBINDVERTEXARRAYPROC BindVertexArray;
    PFNGLDELETEVERTEXARRAYSPROC DeleteVertexArrays;
    PFNGLGENBUFFERSPROC GenBuffers;
    PFNGLBINDBUFFERPROC BindBuffer;
    PFNGLBUFFERDATAPROC BufferData;
    PFNGLDELETEBUFFERSPROC DeleteBuffers;
    PFNGLENABLEVERTEXATTRIBARRAYPROC EnableVertexAttribArray;
    PFNGLVERTEXATTRIBPOINTERPROC VertexAttribPointer;
    PFNGLDRAWELEMENTSPROC DrawElements;
    PFNGLVIEWPORTPROC Viewport;
    PFNGLCLEARCOLORPROC ClearColor;
    PFNGLCLEARPROC Clear;
    PFNGLENABLEPROC Enable;
    PFNGLDISABLEPROC Disable;
    PFNGLDEPTHFUNCPROC DepthFunc;
    PFNGLCULLFACEPROC CullFace;
    PFNGLFRONTFACEPROC FrontFace;
    PFNGLBLENDFUNCPROC BlendFunc;
    PFNGLPOLYGONMODEPROC PolygonMode;
    PFNGLGETINTEGERVPROC GetIntegerv;
    PFNGLGETFLOATVPROC GetFloatv;
    PFNGLGETBOOLEANVPROC GetBooleanv;
    PFNGLISENABLEDPROC IsEnabled;
    PFNGLCOLORMASKPROC ColorMask;
    PFNGLDEPTHMASKPROC DepthMask;
    PFNGLBLENDFUNCSEPARATEPROC BlendFuncSeparate;
    PFNGLCLEARDEPTHPROC ClearDepth;
    PFNGLGENTEXTURESPROC GenTextures;
    PFNGLBINDTEXTUREPROC BindTexture;
    PFNGLTEXIMAGE2DPROC TexImage2D;
    PFNGLTEXPARAMETERIPROC TexParameteri;
    PFNGLGENERATEMIPMAPPROC GenerateMipmap;
    PFNGLACTIVETEXTUREPROC ActiveTexture;
    PFNGLDELETETEXTURESPROC DeleteTextures;
    PFNGLPIXELSTOREIPROC PixelStorei;
} M3D_GLApi;

typedef struct M3D_Uniforms {
    M3D_GLint model;
    M3D_GLint normal_matrix;
    M3D_GLint view_projection;
    M3D_GLint camera_position;
    M3D_GLint base_color;
    M3D_GLint roughness;
    M3D_GLint metallic;
    M3D_GLint opacity;
    M3D_GLint emissive;
    M3D_GLint emissive_color;
    M3D_GLint clearcoat;
    M3D_GLint sheen;
    M3D_GLint light_direction;
    M3D_GLint light_radiance;
    M3D_GLint ambient;
    M3D_GLint point_count;
    M3D_GLint point_position_range;
    M3D_GLint point_color_intensity;
    M3D_GLint use_albedo;
    M3D_GLint use_normal;
    M3D_GLint use_orm;
    M3D_GLint albedo_map;
    M3D_GLint normal_map;
    M3D_GLint orm_map;
} M3D_Uniforms;


typedef struct M3D_GLState {
    M3D_GLint viewport[4];
    M3D_GLfloat clear_color[4];
    M3D_GLfloat clear_depth;
    M3D_GLint depth_func;
    M3D_GLint cull_face_mode;
    M3D_GLint front_face;
    M3D_GLint blend_src_rgb;
    M3D_GLint blend_dst_rgb;
    M3D_GLint blend_src_alpha;
    M3D_GLint blend_dst_alpha;
    M3D_GLint current_program;
    M3D_GLint vertex_array;
    M3D_GLint array_buffer;
    M3D_GLint active_texture;
    M3D_GLint texture_2d[3];
    M3D_GLint polygon_mode[2];
    M3D_GLboolean depth_test;
    M3D_GLboolean cull_face;
    M3D_GLboolean blend;
    M3D_GLboolean scissor;
    M3D_GLboolean framebuffer_srgb;
    M3D_GLboolean depth_write;
    M3D_GLboolean color_write[4];
    int valid;
} M3D_GLState;

struct M3D_GpuRenderer {
    M3D_GLApi gl;
    M3D_Uniforms uniforms;
    M3D_GLuint program;
    M3D_GLProcResolver resolver;
    uint32_t width;
    uint32_t height;
    int32_t viewport_x;
    int32_t viewport_y;
    float clear_red;
    float clear_green;
    float clear_blue;
    float clear_alpha;
    int depth_test;
    int culling;
    int blending;
    int wireframe;
    int in_frame;
    float ambient;
    M3D_Vec3 light_direction;
    M3D_Vec3 light_color;
    float light_intensity;
    M3D_PointLight point_lights[M3D_MAX_POINT_LIGHTS];
    uint32_t point_light_mask;
    M3D_GLState saved_state;
};

struct M3D_GpuMesh {
    const M3D_GpuRenderer *owner;
    M3D_GLApi gl;
    M3D_GLuint vao;
    M3D_GLuint vertex_buffer;
    M3D_GLuint index_buffer;
    M3D_GLsizei index_count;
};

struct M3D_GpuTexture {
    const M3D_GpuRenderer *owner;
    M3D_GLApi gl;
    M3D_GLuint texture;
    uint32_t width;
    uint32_t height;
};

#define M3D_GL_FALSE 0u
#define M3D_GL_TRUE 1u
#define M3D_GL_VERTEX_SHADER 0x8B31u
#define M3D_GL_FRAGMENT_SHADER 0x8B30u
#define M3D_GL_COMPILE_STATUS 0x8B81u
#define M3D_GL_LINK_STATUS 0x8B82u
#define M3D_GL_INFO_LOG_LENGTH 0x8B84u
#define M3D_GL_MAJOR_VERSION 0x821Bu
#define M3D_GL_MINOR_VERSION 0x821Cu
#define M3D_GL_ARRAY_BUFFER 0x8892u
#define M3D_GL_ELEMENT_ARRAY_BUFFER 0x8893u
#define M3D_GL_STATIC_DRAW 0x88E4u
#define M3D_GL_FLOAT 0x1406u
#define M3D_GL_UNSIGNED_INT 0x1405u
#define M3D_GL_TRIANGLES 0x0004u
#define M3D_GL_COLOR_BUFFER_BIT 0x00004000u
#define M3D_GL_DEPTH_BUFFER_BIT 0x00000100u
#define M3D_GL_DEPTH_TEST 0x0B71u
#define M3D_GL_CULL_FACE 0x0B44u
#define M3D_GL_BLEND 0x0BE2u
#define M3D_GL_BACK 0x0405u
#define M3D_GL_LESS 0x0201u
#define M3D_GL_SRC_ALPHA 0x0302u
#define M3D_GL_ONE_MINUS_SRC_ALPHA 0x0303u
#define M3D_GL_FRONT_AND_BACK 0x0408u
#define M3D_GL_LINE 0x1B01u
#define M3D_GL_FILL 0x1B02u
#define M3D_GL_TEXTURE_2D 0x0DE1u
#define M3D_GL_TEXTURE0 0x84C0u
#define M3D_GL_TEXTURE_MIN_FILTER 0x2801u
#define M3D_GL_TEXTURE_MAG_FILTER 0x2800u
#define M3D_GL_TEXTURE_WRAP_S 0x2802u
#define M3D_GL_TEXTURE_WRAP_T 0x2803u
#define M3D_GL_LINEAR 0x2601u
#define M3D_GL_LINEAR_MIPMAP_LINEAR 0x2703u
#define M3D_GL_REPEAT 0x2901u
#define M3D_GL_RGBA 0x1908u
#define M3D_GL_RGBA8 0x8058u
#define M3D_GL_SRGB8_ALPHA8 0x8C43u
#define M3D_GL_UNSIGNED_BYTE 0x1401u
#define M3D_GL_UNPACK_ALIGNMENT 0x0CF5u
#define M3D_GL_VIEWPORT 0x0BA2u
#define M3D_GL_COLOR_CLEAR_VALUE 0x0C22u
#define M3D_GL_DEPTH_CLEAR_VALUE 0x0B73u
#define M3D_GL_DEPTH_FUNC 0x0B74u
#define M3D_GL_CULL_FACE_MODE 0x0B45u
#define M3D_GL_BLEND_DST_RGB 0x80C8u
#define M3D_GL_BLEND_SRC_RGB 0x80C9u
#define M3D_GL_BLEND_DST_ALPHA 0x80CAu
#define M3D_GL_BLEND_SRC_ALPHA 0x80CBu
#define M3D_GL_CURRENT_PROGRAM 0x8B8Du
#define M3D_GL_VERTEX_ARRAY_BINDING 0x85B5u
#define M3D_GL_ARRAY_BUFFER_BINDING 0x8894u
#define M3D_GL_ACTIVE_TEXTURE 0x84E0u
#define M3D_GL_TEXTURE_BINDING_2D 0x8069u
#define M3D_GL_POLYGON_MODE 0x0B40u
#define M3D_GL_DEPTH_WRITEMASK 0x0B72u
#define M3D_GL_COLOR_WRITEMASK 0x0C23u
#define M3D_GL_SCISSOR_TEST 0x0C11u
#define M3D_GL_CONTEXT_PROFILE_MASK 0x9126u
#define M3D_GL_CONTEXT_CORE_PROFILE_BIT 0x00000001u
#define M3D_GL_FRONT 0x0404u
#define M3D_GL_ONE 1u
#define M3D_GL_CW 0x0900u
#define M3D_GL_CCW 0x0901u
#define M3D_GL_FRONT_FACE 0x0B46u
#define M3D_GL_FRAMEBUFFER_SRGB 0x8DB9u
#define M3D_GL_PIXEL_UNPACK_BUFFER 0x88ECu
#define M3D_GL_PIXEL_UNPACK_BUFFER_BINDING 0x88EFu
#define M3D_GL_UNPACK_ROW_LENGTH 0x0CF2u
#define M3D_GL_UNPACK_SKIP_ROWS 0x0CF3u
#define M3D_GL_UNPACK_SKIP_PIXELS 0x0CF4u

static M3D_Status gpu_error(M3D_Status status, const char *message) {
    m3d_set_last_error(message);
    return status;
}

static int gpu_load_proc(M3D_GLProcResolver resolver, const char *name, void *target, size_t size) {
    M3D_GLProc proc;
    if (!resolver || !target || size != sizeof(proc))
        return 0;
    proc = resolver(name);
    if (!proc)
        return 0;
    memcpy(target, &proc, size);
    return 1;
}

#define M3D_LOAD_GL(member, name) \
    do { \
        if (!gpu_load_proc(r->resolver, name, &r->gl.member, sizeof(r->gl.member))) { \
            free(r); \
            return gpu_error(M3D_ERROR_UNSUPPORTED, "gpu_renderer_create: required OpenGL function is unavailable"); \
        } \
    } while (0)

static void gpu_capture_state(M3D_GpuRenderer *r, M3D_GLState *state) {
    unsigned i;
    memset(state, 0, sizeof(*state));
    r->gl.GetIntegerv(M3D_GL_VIEWPORT, state->viewport);
    r->gl.GetFloatv(M3D_GL_COLOR_CLEAR_VALUE, state->clear_color);
    r->gl.GetFloatv(M3D_GL_DEPTH_CLEAR_VALUE, &state->clear_depth);
    r->gl.GetIntegerv(M3D_GL_DEPTH_FUNC, &state->depth_func);
    r->gl.GetIntegerv(M3D_GL_CULL_FACE_MODE, &state->cull_face_mode);
    r->gl.GetIntegerv(M3D_GL_FRONT_FACE, &state->front_face);
    r->gl.GetIntegerv(M3D_GL_BLEND_SRC_RGB, &state->blend_src_rgb);
    r->gl.GetIntegerv(M3D_GL_BLEND_DST_RGB, &state->blend_dst_rgb);
    r->gl.GetIntegerv(M3D_GL_BLEND_SRC_ALPHA, &state->blend_src_alpha);
    r->gl.GetIntegerv(M3D_GL_BLEND_DST_ALPHA, &state->blend_dst_alpha);
    r->gl.GetIntegerv(M3D_GL_CURRENT_PROGRAM, &state->current_program);
    r->gl.GetIntegerv(M3D_GL_VERTEX_ARRAY_BINDING, &state->vertex_array);
    r->gl.GetIntegerv(M3D_GL_ARRAY_BUFFER_BINDING, &state->array_buffer);
    r->gl.GetIntegerv(M3D_GL_ACTIVE_TEXTURE, &state->active_texture);
    r->gl.GetIntegerv(M3D_GL_POLYGON_MODE, state->polygon_mode);
    r->gl.GetBooleanv(M3D_GL_DEPTH_WRITEMASK, &state->depth_write);
    r->gl.GetBooleanv(M3D_GL_COLOR_WRITEMASK, state->color_write);
    state->depth_test = r->gl.IsEnabled(M3D_GL_DEPTH_TEST);
    state->cull_face = r->gl.IsEnabled(M3D_GL_CULL_FACE);
    state->blend = r->gl.IsEnabled(M3D_GL_BLEND);
    state->scissor = r->gl.IsEnabled(M3D_GL_SCISSOR_TEST);
    state->framebuffer_srgb = r->gl.IsEnabled(M3D_GL_FRAMEBUFFER_SRGB);
    for (i = 0; i < 3u; ++i) {
        r->gl.ActiveTexture(M3D_GL_TEXTURE0 + i);
        r->gl.GetIntegerv(M3D_GL_TEXTURE_BINDING_2D, &state->texture_2d[i]);
    }
    r->gl.ActiveTexture((M3D_GLenum)state->active_texture);
    state->valid = 1;
}

static void gpu_restore_state(M3D_GpuRenderer *r, const M3D_GLState *state) {
    unsigned i;
    if (!state || !state->valid)
        return;
    r->gl.UseProgram((M3D_GLuint)state->current_program);
    r->gl.BindVertexArray((M3D_GLuint)state->vertex_array);
    r->gl.BindBuffer(M3D_GL_ARRAY_BUFFER, (M3D_GLuint)state->array_buffer);
    for (i = 0; i < 3u; ++i) {
        r->gl.ActiveTexture(M3D_GL_TEXTURE0 + i);
        r->gl.BindTexture(M3D_GL_TEXTURE_2D, (M3D_GLuint)state->texture_2d[i]);
    }
    r->gl.ActiveTexture((M3D_GLenum)state->active_texture);
    r->gl.Viewport(state->viewport[0], state->viewport[1], state->viewport[2], state->viewport[3]);
    r->gl.ClearColor(state->clear_color[0], state->clear_color[1],
                     state->clear_color[2], state->clear_color[3]);
    r->gl.ClearDepth((double)state->clear_depth);
    r->gl.DepthFunc((M3D_GLenum)state->depth_func);
    r->gl.CullFace((M3D_GLenum)state->cull_face_mode);
    r->gl.FrontFace((M3D_GLenum)state->front_face);
    r->gl.BlendFuncSeparate((M3D_GLenum)state->blend_src_rgb,
                            (M3D_GLenum)state->blend_dst_rgb,
                            (M3D_GLenum)state->blend_src_alpha,
                            (M3D_GLenum)state->blend_dst_alpha);
    r->gl.PolygonMode(M3D_GL_FRONT_AND_BACK, (M3D_GLenum)state->polygon_mode[0]);
    r->gl.ColorMask(state->color_write[0], state->color_write[1],
                    state->color_write[2], state->color_write[3]);
    r->gl.DepthMask(state->depth_write);
    if (state->depth_test) r->gl.Enable(M3D_GL_DEPTH_TEST); else r->gl.Disable(M3D_GL_DEPTH_TEST);
    if (state->cull_face) r->gl.Enable(M3D_GL_CULL_FACE); else r->gl.Disable(M3D_GL_CULL_FACE);
    if (state->blend) r->gl.Enable(M3D_GL_BLEND); else r->gl.Disable(M3D_GL_BLEND);
    if (state->scissor) r->gl.Enable(M3D_GL_SCISSOR_TEST); else r->gl.Disable(M3D_GL_SCISSOR_TEST);
    if (state->framebuffer_srgb) r->gl.Enable(M3D_GL_FRAMEBUFFER_SRGB); else r->gl.Disable(M3D_GL_FRAMEBUFFER_SRGB);
}

static const char m3d_vertex_shader[] =
    "#version 330 core\n"
    "layout(location=0) in vec3 aPosition;\n"
    "layout(location=1) in vec3 aNormal;\n"
    "layout(location=2) in vec2 aUV;\n"
    "layout(location=3) in vec4 aColor;\n"
    "uniform mat4 uModel;\n"
    "uniform mat3 uNormalMatrix;\n"
    "uniform mat4 uViewProjection;\n"
    "out vec3 vWorldPosition;\n"
    "out vec3 vWorldNormal;\n"
    "out vec2 vUV;\n"
    "out vec4 vColor;\n"
    "void main() {\n"
    "    vec4 world = uModel * vec4(aPosition, 1.0);\n"
    "    vWorldPosition = world.xyz;\n"
    "    vWorldNormal = normalize(uNormalMatrix * aNormal);\n"
    "    vUV = aUV;\n"
    "    vColor = aColor;\n"
    "    gl_Position = uViewProjection * world;\n"
    "}\n";

static const char *const m3d_fragment_shader_parts[] = {
    "#version 330 core\n"
    "in vec3 vWorldPosition;\n"
    "in vec3 vWorldNormal;\n"
    "in vec2 vUV;\n"
    "in vec4 vColor;\n"
    "out vec4 outColor;\n"
    "uniform vec3 uCameraPosition;\n"
    "uniform vec4 uBaseColor;\n"
    "uniform float uRoughness;\n"
    "uniform float uMetallic;\n"
    "uniform float uOpacity;\n"
    "uniform float uEmissive;\n"
    "uniform vec3 uEmissiveColor;\n"
    "uniform float uClearcoat;\n"
    "uniform float uSheen;\n"
    "uniform vec3 uLightDirection;\n"
    "uniform vec3 uLightRadiance;\n"
    "uniform float uAmbient;\n"
    "uniform int uPointCount;\n"
    "uniform vec4 uPointPositionRange[8];\n"
    "uniform vec4 uPointColorIntensity[8];\n"
    "uniform int uUseAlbedo;\n"
    "uniform int uUseNormal;\n"
    "uniform int uUseOrm;\n"
    "uniform sampler2D uAlbedoMap;\n"
    "uniform sampler2D uNormalMap;\n"
    "uniform sampler2D uOrmMap;\n"
    "const float PI = 3.14159265358979323846;\n"
    "vec3 srgbToLinear(vec3 c) {\n"
    "    bvec3 low = lessThanEqual(c, vec3(0.04045));\n"
    "    vec3 a = c / 12.92;\n"
    "    vec3 b = pow((c + 0.055) / 1.055, vec3(2.4));\n"
    "    return mix(b, a, low);\n"
    "}\n"
    "vec3 linearToSrgb(vec3 c) {\n"
    "    c = max(c, vec3(0.0));\n"
    "    bvec3 low = lessThanEqual(c, vec3(0.0031308));\n"
    "    vec3 a = c * 12.92;\n"
    "    vec3 b = 1.055 * pow(c, vec3(1.0 / 2.4)) - 0.055;\n"
    "    return mix(b, a, low);\n"
    "}\n"
    "vec3 acesFilmic(vec3 x) {\n"
    "    x = max(x, vec3(0.0));\n"
    "    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);\n"
    "}\n"
    "vec3 fresnelSchlick(float cosTheta, vec3 f0) {\n"
    "    float f = pow(1.0 - clamp(cosTheta, 0.0, 1.0), 5.0);\n"
    "    return f0 + (1.0 - f0) * f;\n"
    "}\n"
    "float distributionGGX(float ndoth, float roughness) {\n"
    "    float a = roughness * roughness;\n"
    "    float a2 = a * a;\n"
    "    float d = ndoth * ndoth * (a2 - 1.0) + 1.0;\n"
    "    return a2 / max(PI * d * d, 0.00001);\n"
    "}\n"
    "float geometrySchlickGGX(float ndotv, float roughness) {\n"
    "    float k = (roughness + 1.0);\n"
    "    k = (k * k) * 0.125;\n"
    "    return ndotv / max(ndotv * (1.0 - k) + k, 0.00001);\n"
    "}\n"
    "float distributionCharlie(float ndoth, float roughness) {\n"
    "    float invR = 1.0 / max(roughness, 0.07);\n"
    "    float sin2H = max(1.0 - ndoth * ndoth, 0.0);\n"
    "    return (2.0 + invR) * pow(sin2H, 0.5 * invR) / (2.0 * PI);\n"
    "}\n"
    "float visibilityNeubelt(float ndotv, float ndotl) {\n"
    "    return 1.0 / max(4.0 * (ndotv + ndotl - ndotv * ndotl), 0.0001);\n"
    "}\n"
    "vec3 directLight(vec3 albedo, vec3 n, vec3 v, vec3 l, vec3 radiance, float roughness, float metallic, float clearcoat, float sheen) {\n"
    "    float ndotl = max(dot(n, l), 0.0);\n"
    "    float ndotv = max(dot(n, v), 0.001);\n"
    "    if (ndotl <= 0.0) return vec3(0.0);\n"
    "    vec3 halfSum = l + v;\n"
    "    float halfLength = length(halfSum);\n"
    "    if (halfLength <= 0.000001) return vec3(0.0);\n"
    "    vec3 h = halfSum / halfLength;\n"
    "    float ndoth = max(dot(n, h), 0.0);\n"
    "    float vdoth = max(dot(v, h), 0.0);\n"
    "    vec3 f0 = mix(vec3(0.04), albedo, metallic);\n"
    "    vec3 f = fresnelSchlick(vdoth, f0);\n"
    "    float d = distributionGGX(ndoth, roughness);\n"
    "    float g = geometrySchlickGGX(ndotv, roughness) * geometrySchlickGGX(ndotl, roughness);\n"
    "    vec3 specular = f * (d * g / max(4.0 * ndotv * ndotl, 0.0001));\n"
    "    vec3 diffuseWeight = (vec3(1.0) - f) * (1.0 - metallic);\n"
    "    vec3 diffuse = diffuseWeight * albedo / PI;\n"
,
    "    float coatF = 0.04 + 0.96 * pow(1.0 - ndotv, 5.0);\n"
    "    vec3 result = (diffuse + specular) * radiance * ndotl * (1.0 - clearcoat * coatF);\n"
    "    if (clearcoat > 0.0001) {\n"
    "        const float coatRoughness = 0.22;\n"
    "        vec3 coatFresnel = fresnelSchlick(vdoth, vec3(0.04));\n"
    "        float coatD = distributionGGX(ndoth, coatRoughness);\n"
    "        float coatG = geometrySchlickGGX(ndotv, coatRoughness) * geometrySchlickGGX(ndotl, coatRoughness);\n"
    "        vec3 coatSpec = coatFresnel * (coatD * coatG / max(4.0 * ndotv * ndotl, 0.0001));\n"
    "        result += coatSpec * radiance * (clearcoat * ndotl);\n"
    "    }\n"
    "    if (sheen > 0.0001 && metallic < 0.999) {\n"
    "        float sheenD = distributionCharlie(ndoth, max(roughness, 0.35));\n"
    "        float sheenV = visibilityNeubelt(ndotv, ndotl);\n"
    "        result += albedo * radiance * (sheen * (1.0 - metallic) * sheenD * sheenV * ndotl * 0.5);\n"
    "    }\n"
    "    return result;\n"
    "}\n"
    "vec3 mappedNormal(vec3 baseNormal) {\n"
    "    vec3 n = normalize(baseNormal);\n"
    "    if (uUseNormal == 0) return n;\n"
    "    vec3 mapNormal = texture(uNormalMap, vUV).xyz * 2.0 - 1.0;\n"
    "    vec3 dp1 = dFdx(vWorldPosition);\n"
    "    vec3 dp2 = dFdy(vWorldPosition);\n"
    "    vec2 duv1 = dFdx(vUV);\n"
    "    vec2 duv2 = dFdy(vUV);\n"
    "    vec3 tangentRaw = dp1 * duv2.y - dp2 * duv1.y;\n"
    "    vec3 bitangentRaw = -dp1 * duv2.x + dp2 * duv1.x;\n"
    "    vec3 tangentOrtho = tangentRaw - n * dot(n, tangentRaw);\n"
    "    float tangentLength = length(tangentOrtho);\n"
    "    if (tangentLength < 0.000001 || length(bitangentRaw) < 0.000001) return n;\n"
    "    vec3 t = tangentOrtho / tangentLength;\n"
    "    float handedness = dot(cross(n, t), bitangentRaw) < 0.0 ? -1.0 : 1.0;\n"
    "    vec3 b = normalize(cross(n, t)) * handedness;\n"
    "    float mapLength = length(mapNormal);\n"
    "    if (mapLength < 0.000001) return n;\n"
    "    return normalize(mat3(t, b, n) * (mapNormal / mapLength));\n"
    "}\n"
    "void main() {\n"
    "    vec4 base = uBaseColor * vColor;\n"
    "    vec3 albedo = srgbToLinear(max(uBaseColor.rgb, vec3(0.0))) * srgbToLinear(max(vColor.rgb, vec3(0.0)));\n"
    "    if (uUseAlbedo != 0) {\n"
    "        vec4 albedoSample = texture(uAlbedoMap, vUV);\n"
    "        albedo *= albedoSample.rgb;\n"
    "        base.a *= albedoSample.a;\n"
    "    }\n"
    "    vec3 n = mappedNormal(normalize(vWorldNormal));\n"
    "    vec3 viewDelta = uCameraPosition - vWorldPosition;\n"
    "    float viewLength = length(viewDelta);\n"
    "    vec3 v = viewLength > 0.000001 ? viewDelta / viewLength : n;\n"
    "    float roughness = clamp(uRoughness, 0.045, 1.0);\n"
    "    float metallic = clamp(uMetallic, 0.0, 1.0);\n"
    "    float ao = 1.0;\n"
    "    if (uUseOrm != 0) {\n"
    "        vec3 orm = texture(uOrmMap, vUV).rgb;\n"
    "        ao = clamp(orm.r, 0.0, 1.0);\n"
    "        roughness = clamp(roughness * orm.g, 0.045, 1.0);\n"
    "        metallic = clamp(metallic * orm.b, 0.0, 1.0);\n"
    "    }\n"
    "    vec3 color = directLight(albedo, n, v, normalize(-uLightDirection), uLightRadiance, roughness, metallic, uClearcoat, uSheen);\n"
    "    for (int i = 0; i < uPointCount; ++i) {\n"
    "        vec3 delta = uPointPositionRange[i].xyz - vWorldPosition;\n"
    "        float distanceToLight = length(delta);\n"
    "        float range = uPointPositionRange[i].w;\n"
    "        if (distanceToLight > 0.0001 && distanceToLight < range) {\n"
    "            float fade = 1.0 - distanceToLight / range;\n"
,
    "            float attenuation = fade * fade / max(distanceToLight * distanceToLight, 0.01);\n"
    "            vec3 radiance = uPointColorIntensity[i].rgb * uPointColorIntensity[i].a * attenuation;\n"
    "            color += directLight(albedo, n, v, delta / distanceToLight, radiance, roughness, metallic, uClearcoat, uSheen);\n"
    "        }\n"
    "    }\n"
    "    float hemi = 0.62 + 0.38 * clamp(n.y * 0.5 + 0.5, 0.0, 1.0);\n"
    "    color += albedo * (uAmbient * hemi * ao * (1.0 - metallic));\n"
    "    vec3 f0 = mix(vec3(0.04), albedo, metallic);\n"
    "    vec3 environment = mix(vec3(0.20, 0.22, 0.26), vec3(0.58, 0.62, 0.70), clamp(n.y * 0.5 + 0.5, 0.0, 1.0));\n"
    "    color += f0 * environment * (uAmbient * (0.72 + 0.28 * (1.0 - roughness)) * ao);\n"
    "    color += vec3(0.04) * (uClearcoat * uAmbient * 0.08 * ao);\n"
    "    color += albedo * (uSheen * uAmbient * 0.025 * ao * (1.0 - metallic));\n"
    "    color += uEmissiveColor * uEmissive;\n"
    "    color = linearToSrgb(acesFilmic(color));\n"
    "    outColor = vec4(color, base.a * uOpacity);\n"
    "}\n"
};
static int gpu_create_program(M3D_GpuRenderer *r) {
    M3D_GLuint vertex = 0, fragment = 0, program = 0;
    M3D_GLint compiled = 0, linked = 0, log_length = 0;
    M3D_GLsizei written = 0;
    char log[2048];
    const M3D_GLchar *source;
    vertex = r->gl.CreateShader(M3D_GL_VERTEX_SHADER);
    if (!vertex)
        goto fail;
    source = m3d_vertex_shader;
    r->gl.ShaderSource(vertex, 1, &source, NULL);
    r->gl.CompileShader(vertex);
    r->gl.GetShaderiv(vertex, M3D_GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        r->gl.GetShaderiv(vertex, M3D_GL_INFO_LOG_LENGTH, &log_length);
        if (log_length > 0) {
            r->gl.GetShaderInfoLog(vertex, (M3D_GLsizei)sizeof(log), &written, log);
            log[sizeof(log) - 1u] = '\0';
            m3d_set_last_error(log);
        }
        goto fail;
    }
    fragment = r->gl.CreateShader(M3D_GL_FRAGMENT_SHADER);
    if (!fragment)
        goto fail;
    {
        const M3D_GLchar *parts[sizeof(m3d_fragment_shader_parts) / sizeof(m3d_fragment_shader_parts[0])];
        size_t i;
        for (i = 0; i < sizeof(parts) / sizeof(parts[0]); ++i)
            parts[i] = m3d_fragment_shader_parts[i];
        r->gl.ShaderSource(fragment, (M3D_GLsizei)(sizeof(parts) / sizeof(parts[0])), parts, NULL);
    }
    r->gl.CompileShader(fragment);
    r->gl.GetShaderiv(fragment, M3D_GL_COMPILE_STATUS, &compiled);
    if (!compiled) {
        r->gl.GetShaderiv(fragment, M3D_GL_INFO_LOG_LENGTH, &log_length);
        if (log_length > 0) {
            r->gl.GetShaderInfoLog(fragment, (M3D_GLsizei)sizeof(log), &written, log);
            log[sizeof(log) - 1u] = '\0';
            m3d_set_last_error(log);
        }
        goto fail;
    }
    program = r->gl.CreateProgram();
    if (!program)
        goto fail;
    r->gl.AttachShader(program, vertex);
    r->gl.AttachShader(program, fragment);
    r->gl.LinkProgram(program);
    r->gl.GetProgramiv(program, M3D_GL_LINK_STATUS, &linked);
    if (!linked) {
        r->gl.GetProgramiv(program, M3D_GL_INFO_LOG_LENGTH, &log_length);
        if (log_length > 0) {
            r->gl.GetProgramInfoLog(program, (M3D_GLsizei)sizeof(log), &written, log);
            log[sizeof(log) - 1u] = '\0';
            m3d_set_last_error(log);
        }
        goto fail;
    }
    r->gl.DeleteShader(vertex);
    r->gl.DeleteShader(fragment);
    r->program = program;
    return 1;
fail:
    if (program)
        r->gl.DeleteProgram(program);
    if (vertex)
        r->gl.DeleteShader(vertex);
    if (fragment)
        r->gl.DeleteShader(fragment);
    if (!m3d_get_last_error() || strcmp(m3d_get_last_error(), "no error") == 0)
        m3d_set_last_error("gpu_renderer_create: failed to compile or link the built-in PBR shaders");
    return 0;
}

static M3D_GLint gpu_uniform(M3D_GpuRenderer *r, const char *name) {
    return r->gl.GetUniformLocation(r->program, name);
}

static void gpu_get_uniforms(M3D_GpuRenderer *r) {
    r->uniforms.model = gpu_uniform(r, "uModel");
    r->uniforms.normal_matrix = gpu_uniform(r, "uNormalMatrix");
    r->uniforms.view_projection = gpu_uniform(r, "uViewProjection");
    r->uniforms.camera_position = gpu_uniform(r, "uCameraPosition");
    r->uniforms.base_color = gpu_uniform(r, "uBaseColor");
    r->uniforms.roughness = gpu_uniform(r, "uRoughness");
    r->uniforms.metallic = gpu_uniform(r, "uMetallic");
    r->uniforms.opacity = gpu_uniform(r, "uOpacity");
    r->uniforms.emissive = gpu_uniform(r, "uEmissive");
    r->uniforms.emissive_color = gpu_uniform(r, "uEmissiveColor");
    r->uniforms.clearcoat = gpu_uniform(r, "uClearcoat");
    r->uniforms.sheen = gpu_uniform(r, "uSheen");
    r->uniforms.light_direction = gpu_uniform(r, "uLightDirection");
    r->uniforms.light_radiance = gpu_uniform(r, "uLightRadiance");
    r->uniforms.ambient = gpu_uniform(r, "uAmbient");
    r->uniforms.point_count = gpu_uniform(r, "uPointCount");
    r->uniforms.point_position_range = gpu_uniform(r, "uPointPositionRange[0]");
    r->uniforms.point_color_intensity = gpu_uniform(r, "uPointColorIntensity[0]");
    r->uniforms.use_albedo = gpu_uniform(r, "uUseAlbedo");
    r->uniforms.use_normal = gpu_uniform(r, "uUseNormal");
    r->uniforms.use_orm = gpu_uniform(r, "uUseOrm");
    r->uniforms.albedo_map = gpu_uniform(r, "uAlbedoMap");
    r->uniforms.normal_map = gpu_uniform(r, "uNormalMap");
    r->uniforms.orm_map = gpu_uniform(r, "uOrmMap");
}

static int gpu_matrix_finite(M3D_Mat4 matrix) {
    unsigned i;
    for (i = 0; i < 16u; ++i)
        if (!isfinite(matrix.m[i]))
            return 0;
    return 1;
}

static int gpu_valid_material(const M3D_GpuMaterial *m) {
    return m && isfinite(m->base_color.x) && isfinite(m->base_color.y) &&
           isfinite(m->base_color.z) && isfinite(m->base_color.w) &&
           isfinite(m->roughness) && m->roughness >= 0.0f && m->roughness <= 1.0f &&
           isfinite(m->metallic) && m->metallic >= 0.0f && m->metallic <= 1.0f &&
           isfinite(m->opacity) && m->opacity >= 0.0f && m->opacity <= 1.0f &&
           isfinite(m->emissive) && m->emissive >= 0.0f &&
           isfinite(m->emissive_color.x) && isfinite(m->emissive_color.y) &&
           isfinite(m->emissive_color.z) && m->emissive_color.x >= 0.0f &&
           m->emissive_color.y >= 0.0f && m->emissive_color.z >= 0.0f &&
           isfinite(m->clearcoat) && m->clearcoat >= 0.0f && m->clearcoat <= 1.0f &&
           isfinite(m->sheen) && m->sheen >= 0.0f && m->sheen <= 1.0f;
}

void m3d_gpu_material_init(M3D_GpuMaterial *m) {
    if (!m)
        return;
    memset(m, 0, sizeof(*m));
    m->base_color = (M3D_Vec4){1, 1, 1, 1};
    m->roughness = 0.7f;
    m->opacity = 1.0f;
    m->clearcoat = 0.0f;
    m->sheen = 0.0f;
}

M3D_Status m3d_gpu_renderer_create(const M3D_GpuRendererDesc *d, M3D_GpuRenderer **out) {
    M3D_GpuRenderer *r;
    M3D_GLint major = 0, minor = 0, profile_mask = 0;
    M3D_Vec4 clear;
    if (!out)
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_create: output pointer is required");
    *out = NULL;
    if (!d || !d->get_proc_address || d->width == 0u || d->height == 0u ||
        d->width > 32768u || d->height > 32768u ||
        (d->depth_test != 0 && d->depth_test != 1) ||
        (d->backface_culling != 0 && d->backface_culling != 1) ||
        (d->blending != 0 && d->blending != 1))
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_create: invalid descriptor or GL resolver");
    r = (M3D_GpuRenderer *)calloc(1, sizeof(*r));
    if (!r)
        return gpu_error(M3D_ERROR_OUT_OF_MEMORY, "gpu_renderer_create: allocation failed");
    r->resolver = d->get_proc_address;
    M3D_LOAD_GL(GetIntegerv, "glGetIntegerv");
    M3D_LOAD_GL(GetFloatv, "glGetFloatv");
    M3D_LOAD_GL(GetBooleanv, "glGetBooleanv");
    M3D_LOAD_GL(IsEnabled, "glIsEnabled");
    M3D_LOAD_GL(ColorMask, "glColorMask");
    M3D_LOAD_GL(DepthMask, "glDepthMask");
    M3D_LOAD_GL(BlendFuncSeparate, "glBlendFuncSeparate");
    M3D_LOAD_GL(ClearDepth, "glClearDepth");
    M3D_LOAD_GL(CreateShader, "glCreateShader");
    M3D_LOAD_GL(ShaderSource, "glShaderSource");
    M3D_LOAD_GL(CompileShader, "glCompileShader");
    M3D_LOAD_GL(GetShaderiv, "glGetShaderiv");
    M3D_LOAD_GL(GetShaderInfoLog, "glGetShaderInfoLog");
    M3D_LOAD_GL(DeleteShader, "glDeleteShader");
    M3D_LOAD_GL(CreateProgram, "glCreateProgram");
    M3D_LOAD_GL(AttachShader, "glAttachShader");
    M3D_LOAD_GL(LinkProgram, "glLinkProgram");
    M3D_LOAD_GL(GetProgramiv, "glGetProgramiv");
    M3D_LOAD_GL(GetProgramInfoLog, "glGetProgramInfoLog");
    M3D_LOAD_GL(DeleteProgram, "glDeleteProgram");
    M3D_LOAD_GL(UseProgram, "glUseProgram");
    M3D_LOAD_GL(GetUniformLocation, "glGetUniformLocation");
    M3D_LOAD_GL(UniformMatrix4fv, "glUniformMatrix4fv");
    M3D_LOAD_GL(UniformMatrix3fv, "glUniformMatrix3fv");
    M3D_LOAD_GL(Uniform3f, "glUniform3f");
    M3D_LOAD_GL(Uniform4f, "glUniform4f");
    M3D_LOAD_GL(Uniform1f, "glUniform1f");
    M3D_LOAD_GL(Uniform1i, "glUniform1i");
    M3D_LOAD_GL(Uniform4fv, "glUniform4fv");
    M3D_LOAD_GL(GenVertexArrays, "glGenVertexArrays");
    M3D_LOAD_GL(BindVertexArray, "glBindVertexArray");
    M3D_LOAD_GL(DeleteVertexArrays, "glDeleteVertexArrays");
    M3D_LOAD_GL(GenBuffers, "glGenBuffers");
    M3D_LOAD_GL(BindBuffer, "glBindBuffer");
    M3D_LOAD_GL(BufferData, "glBufferData");
    M3D_LOAD_GL(DeleteBuffers, "glDeleteBuffers");
    M3D_LOAD_GL(EnableVertexAttribArray, "glEnableVertexAttribArray");
    M3D_LOAD_GL(VertexAttribPointer, "glVertexAttribPointer");
    M3D_LOAD_GL(DrawElements, "glDrawElements");
    M3D_LOAD_GL(Viewport, "glViewport");
    M3D_LOAD_GL(ClearColor, "glClearColor");
    M3D_LOAD_GL(Clear, "glClear");
    M3D_LOAD_GL(Enable, "glEnable");
    M3D_LOAD_GL(Disable, "glDisable");
    M3D_LOAD_GL(DepthFunc, "glDepthFunc");
    M3D_LOAD_GL(CullFace, "glCullFace");
    M3D_LOAD_GL(FrontFace, "glFrontFace");
    M3D_LOAD_GL(BlendFunc, "glBlendFunc");
    M3D_LOAD_GL(PolygonMode, "glPolygonMode");
    M3D_LOAD_GL(GenTextures, "glGenTextures");
    M3D_LOAD_GL(BindTexture, "glBindTexture");
    M3D_LOAD_GL(TexImage2D, "glTexImage2D");
    M3D_LOAD_GL(TexParameteri, "glTexParameteri");
    M3D_LOAD_GL(GenerateMipmap, "glGenerateMipmap");
    M3D_LOAD_GL(ActiveTexture, "glActiveTexture");
    M3D_LOAD_GL(DeleteTextures, "glDeleteTextures");
    M3D_LOAD_GL(PixelStorei, "glPixelStorei");
    r->gl.GetIntegerv(M3D_GL_MAJOR_VERSION, &major);
    r->gl.GetIntegerv(M3D_GL_MINOR_VERSION, &minor);
    if (major < 3 || (major == 3 && minor < 3)) {
        free(r);
        return gpu_error(M3D_ERROR_UNSUPPORTED, "gpu_renderer_create: OpenGL 3.3 core or newer is required");
    }
    r->gl.GetIntegerv(M3D_GL_CONTEXT_PROFILE_MASK, &profile_mask);
    if ((profile_mask & (M3D_GLint)M3D_GL_CONTEXT_CORE_PROFILE_BIT) == 0) {
        free(r);
        return gpu_error(M3D_ERROR_UNSUPPORTED, "gpu_renderer_create: the current context must use the OpenGL core profile");
    }
    if (!gpu_create_program(r)) {
        char saved[256];
        (void)snprintf(saved, sizeof(saved), "%s", m3d_get_last_error());
        free(r);
        m3d_set_last_error(saved);
        return M3D_ERROR_UNSUPPORTED;
    }
    gpu_get_uniforms(r);
    clear = (M3D_Vec4){(float)((d->clear_color >> 16) & 255u) / 255.0f,
                       (float)((d->clear_color >> 8) & 255u) / 255.0f,
                       (float)(d->clear_color & 255u) / 255.0f,
                       (float)((d->clear_color >> 24) & 255u) / 255.0f};
    r->width = d->width;
    r->height = d->height;
    r->viewport_x = 0;
    r->viewport_y = 0;
    r->clear_red = clear.x;
    r->clear_green = clear.y;
    r->clear_blue = clear.z;
    r->clear_alpha = clear.w;
    r->depth_test = d->depth_test;
    r->culling = d->backface_culling;
    r->blending = d->blending;
    r->ambient = 0.25f;
    r->light_direction = (M3D_Vec3){-0.4f, -1.0f, -0.3f};
    r->light_color = (M3D_Vec3){1, 1, 1};
    r->light_intensity = 1.0f;
    *out = r;
    return M3D_OK;
}

void m3d_gpu_renderer_destroy(M3D_GpuRenderer *r) {
    if (!r)
        return;
    if (r->in_frame) {
        gpu_restore_state(r, &r->saved_state);
        r->saved_state.valid = 0;
        r->in_frame = 0;
    }
    if (r->program)
        r->gl.DeleteProgram(r->program);
    free(r);
}

M3D_Status m3d_gpu_renderer_begin_frame(M3D_GpuRenderer *r) {
    if (!r)
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_begin_frame: renderer is required");
    if (r->in_frame)
        return gpu_error(M3D_ERROR_INVALID_STATE, "gpu_renderer_begin_frame: frame is already active");
    gpu_capture_state(r, &r->saved_state);
    r->gl.Viewport(r->viewport_x, r->viewport_y, (M3D_GLsizei)r->width, (M3D_GLsizei)r->height);
    r->gl.ClearColor(r->clear_red, r->clear_green, r->clear_blue, r->clear_alpha);
    r->gl.ClearDepth(1.0);
    r->gl.DepthFunc(M3D_GL_LESS);
    r->gl.CullFace(M3D_GL_BACK);
    r->gl.FrontFace(M3D_GL_CCW);
    r->gl.PolygonMode(M3D_GL_FRONT_AND_BACK, r->wireframe ? M3D_GL_LINE : M3D_GL_FILL);
    r->gl.ColorMask(M3D_GL_TRUE, M3D_GL_TRUE, M3D_GL_TRUE, M3D_GL_TRUE);
    r->gl.DepthMask(M3D_GL_TRUE);
    r->gl.Disable(M3D_GL_SCISSOR_TEST);
    r->gl.Disable(M3D_GL_FRAMEBUFFER_SRGB);
    if (r->depth_test)
        r->gl.Enable(M3D_GL_DEPTH_TEST);
    else
        r->gl.Disable(M3D_GL_DEPTH_TEST);
    if (r->culling)
        r->gl.Enable(M3D_GL_CULL_FACE);
    else
        r->gl.Disable(M3D_GL_CULL_FACE);
    if (r->blending) {
        r->gl.Enable(M3D_GL_BLEND);
        r->gl.BlendFuncSeparate(M3D_GL_SRC_ALPHA, M3D_GL_ONE_MINUS_SRC_ALPHA,
                                M3D_GL_ONE, M3D_GL_ONE_MINUS_SRC_ALPHA);
    } else {
        r->gl.Disable(M3D_GL_BLEND);
    }
    r->gl.Clear(M3D_GL_COLOR_BUFFER_BIT | (r->depth_test ? M3D_GL_DEPTH_BUFFER_BIT : 0u));
    r->in_frame = 1;
    return M3D_OK;
}

M3D_Status m3d_gpu_renderer_end_frame(M3D_GpuRenderer *r) {
    if (!r)
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_end_frame: renderer is required");
    if (!r->in_frame)
        return gpu_error(M3D_ERROR_INVALID_STATE, "gpu_renderer_end_frame: no active frame");
    gpu_restore_state(r, &r->saved_state);
    r->saved_state.valid = 0;
    r->in_frame = 0;
    return M3D_OK;
}

M3D_Status m3d_gpu_renderer_set_viewport(M3D_GpuRenderer *r,
                                          int32_t x,
                                          int32_t y,
                                          uint32_t width,
                                          uint32_t height) {
    if (!r || width == 0u || height == 0u || width > 32768u || height > 32768u)
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_set_viewport: invalid renderer or size");
    r->width = width;
    r->height = height;
    r->viewport_x = x;
    r->viewport_y = y;
    if (r->in_frame)
        r->gl.Viewport(x, y, (M3D_GLsizei)width, (M3D_GLsizei)height);
    return M3D_OK;
}

M3D_Status m3d_gpu_renderer_set_wireframe(M3D_GpuRenderer *r, int enabled) {
    if (!r || (enabled != 0 && enabled != 1))
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_set_wireframe: value must be 0 or 1");
    r->wireframe = enabled;
    if (r->in_frame)
        r->gl.PolygonMode(M3D_GL_FRONT_AND_BACK, enabled ? M3D_GL_LINE : M3D_GL_FILL);
    return M3D_OK;
}

M3D_Status m3d_gpu_renderer_set_ambient(M3D_GpuRenderer *r, float intensity) {
    if (!r || !isfinite(intensity) || intensity < 0.0f || intensity > 4.0f)
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_set_ambient: intensity must be in [0,4]");
    r->ambient = intensity;
    return M3D_OK;
}

M3D_Status m3d_gpu_renderer_set_directional_light(M3D_GpuRenderer *r,
                                                   M3D_Vec3 direction,
                                                   M3D_Vec3 color,
                                                   float intensity) {
    M3D_Vec3 normalized;
    if (!r || !isfinite(direction.x) || !isfinite(direction.y) || !isfinite(direction.z) ||
        !isfinite(color.x) || !isfinite(color.y) || !isfinite(color.z) ||
        color.x < 0.0f || color.y < 0.0f || color.z < 0.0f ||
        !isfinite(intensity) || intensity < 0.0f || intensity > 100.0f ||
        m3d_vec3_normalize(direction, &normalized) != M3D_OK)
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_set_directional_light: invalid light values");
    r->light_direction = normalized;
    r->light_color = color;
    r->light_intensity = intensity;
    return M3D_OK;
}

M3D_Status m3d_gpu_renderer_set_point_light(M3D_GpuRenderer *r,
                                             uint32_t slot,
                                             const M3D_PointLight *light) {
    if (!r || !light || slot >= M3D_MAX_POINT_LIGHTS ||
        !isfinite(light->position.x) || !isfinite(light->position.y) || !isfinite(light->position.z) ||
        !isfinite(light->color.x) || !isfinite(light->color.y) || !isfinite(light->color.z) ||
        light->color.x < 0.0f || light->color.y < 0.0f || light->color.z < 0.0f ||
        !isfinite(light->intensity) || light->intensity < 0.0f || light->intensity > 100000.0f ||
        !isfinite(light->range) || light->range <= 0.0f || light->range > 1000000.0f)
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_set_point_light: invalid light values");
    r->point_lights[slot] = *light;
    r->point_light_mask |= 1u << slot;
    return M3D_OK;
}

M3D_Status m3d_gpu_renderer_clear_point_lights(M3D_GpuRenderer *r) {
    if (!r)
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_clear_point_lights: renderer is required");
    r->point_light_mask = 0;
    memset(r->point_lights, 0, sizeof(r->point_lights));
    return M3D_OK;
}

M3D_Status m3d_gpu_mesh_create(M3D_GpuRenderer *r,
                                const M3D_Mesh *mesh,
                                M3D_GpuMesh **out) {
    M3D_GpuMesh *gpu_mesh;
    M3D_Mesh *temporary = NULL;
    const M3D_Mesh *source = mesh;
    const M3D_Vertex *vertices;
    const uint32_t *indices;
    M3D_MeshInfo info;
    M3D_Status status;
    M3D_GLint previous_vao = 0, previous_array_buffer = 0;
    if (!out)
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_mesh_create: output pointer is required");
    *out = NULL;
    if (!r || !mesh)
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_mesh_create: renderer and mesh are required");
    status = m3d_mesh_get_info(mesh, &info);
    if (status != M3D_OK)
        return status;
    if (!info.has_normals) {
        status = m3d_mesh_clone(mesh, &temporary);
        if (status != M3D_OK)
            return status;
        status = m3d_mesh_calculate_normals(temporary);
        if (status != M3D_OK) {
            m3d_mesh_destroy(temporary);
            return status;
        }
        source = temporary;
        status = m3d_mesh_get_info(source, &info);
        if (status != M3D_OK) {
            m3d_mesh_destroy(temporary);
            return status;
        }
    }
    status = m3d_mesh_get_data(source, &vertices, &indices);
    if (status != M3D_OK) {
        m3d_mesh_destroy(temporary);
        return status;
    }
    if (info.index_count > (uint32_t)INT32_MAX ||
        (uint64_t)info.vertex_count * sizeof(*vertices) > (uint64_t)PTRDIFF_MAX ||
        (uint64_t)info.index_count * sizeof(*indices) > (uint64_t)PTRDIFF_MAX) {
        m3d_mesh_destroy(temporary);
        return gpu_error(M3D_ERROR_OUT_OF_RANGE, "gpu_mesh_create: mesh is too large for OpenGL buffers");
    }
    gpu_mesh = (M3D_GpuMesh *)calloc(1, sizeof(*gpu_mesh));
    if (!gpu_mesh) {
        m3d_mesh_destroy(temporary);
        return gpu_error(M3D_ERROR_OUT_OF_MEMORY, "gpu_mesh_create: allocation failed");
    }
    r->gl.GetIntegerv(M3D_GL_VERTEX_ARRAY_BINDING, &previous_vao);
    r->gl.GetIntegerv(M3D_GL_ARRAY_BUFFER_BINDING, &previous_array_buffer);
    gpu_mesh->owner = r;
    gpu_mesh->gl = r->gl;
    gpu_mesh->index_count = (M3D_GLsizei)info.index_count;
    gpu_mesh->gl.GenVertexArrays(1, &gpu_mesh->vao);
    gpu_mesh->gl.GenBuffers(1, &gpu_mesh->vertex_buffer);
    gpu_mesh->gl.GenBuffers(1, &gpu_mesh->index_buffer);
    if (!gpu_mesh->vao || !gpu_mesh->vertex_buffer || !gpu_mesh->index_buffer) {
        m3d_gpu_mesh_destroy(gpu_mesh);
        m3d_mesh_destroy(temporary);
        return gpu_error(M3D_ERROR_OUT_OF_MEMORY, "gpu_mesh_create: OpenGL resource allocation failed");
    }
    gpu_mesh->gl.BindVertexArray(gpu_mesh->vao);
    gpu_mesh->gl.BindBuffer(M3D_GL_ARRAY_BUFFER, gpu_mesh->vertex_buffer);
    gpu_mesh->gl.BufferData(M3D_GL_ARRAY_BUFFER,
                            (M3D_GLsizeiptr)((size_t)info.vertex_count * sizeof(*vertices)),
                            vertices,
                            M3D_GL_STATIC_DRAW);
    gpu_mesh->gl.BindBuffer(M3D_GL_ELEMENT_ARRAY_BUFFER, gpu_mesh->index_buffer);
    gpu_mesh->gl.BufferData(M3D_GL_ELEMENT_ARRAY_BUFFER,
                            (M3D_GLsizeiptr)((size_t)info.index_count * sizeof(*indices)),
                            indices,
                            M3D_GL_STATIC_DRAW);
    gpu_mesh->gl.EnableVertexAttribArray(0);
    gpu_mesh->gl.VertexAttribPointer(0, 3, M3D_GL_FLOAT, M3D_GL_FALSE,
                                     (M3D_GLsizei)sizeof(M3D_Vertex),
                                     (const void *)offsetof(M3D_Vertex, position));
    gpu_mesh->gl.EnableVertexAttribArray(1);
    gpu_mesh->gl.VertexAttribPointer(1, 3, M3D_GL_FLOAT, M3D_GL_FALSE,
                                     (M3D_GLsizei)sizeof(M3D_Vertex),
                                     (const void *)offsetof(M3D_Vertex, normal));
    gpu_mesh->gl.EnableVertexAttribArray(2);
    gpu_mesh->gl.VertexAttribPointer(2, 2, M3D_GL_FLOAT, M3D_GL_FALSE,
                                     (M3D_GLsizei)sizeof(M3D_Vertex),
                                     (const void *)offsetof(M3D_Vertex, uv));
    gpu_mesh->gl.EnableVertexAttribArray(3);
    gpu_mesh->gl.VertexAttribPointer(3, 4, M3D_GL_FLOAT, M3D_GL_FALSE,
                                     (M3D_GLsizei)sizeof(M3D_Vertex),
                                     (const void *)offsetof(M3D_Vertex, color));
    gpu_mesh->gl.BindVertexArray((M3D_GLuint)previous_vao);
    gpu_mesh->gl.BindBuffer(M3D_GL_ARRAY_BUFFER, (M3D_GLuint)previous_array_buffer);
    m3d_mesh_destroy(temporary);
    *out = gpu_mesh;
    return M3D_OK;
}

void m3d_gpu_mesh_destroy(M3D_GpuMesh *mesh) {
    if (!mesh)
        return;
    if (mesh->index_buffer)
        mesh->gl.DeleteBuffers(1, &mesh->index_buffer);
    if (mesh->vertex_buffer)
        mesh->gl.DeleteBuffers(1, &mesh->vertex_buffer);
    if (mesh->vao)
        mesh->gl.DeleteVertexArrays(1, &mesh->vao);
    free(mesh);
}

M3D_Status m3d_gpu_texture_create(M3D_GpuRenderer *r,
                                  uint32_t width,
                                  uint32_t height,
                                  const uint32_t *pixels,
                                  int linear_data,
                                  M3D_GpuTexture **out) {
    M3D_GpuTexture *texture;
    unsigned char *rgba;
    uint64_t count;
    uint64_t i;
    M3D_GLint previous_active_texture = (M3D_GLint)M3D_GL_TEXTURE0;
    M3D_GLint previous_texture = 0;
    M3D_GLint previous_unpack_alignment = 4;
    M3D_GLint previous_unpack_row_length = 0;
    M3D_GLint previous_unpack_skip_rows = 0;
    M3D_GLint previous_unpack_skip_pixels = 0;
    M3D_GLint previous_unpack_buffer = 0;
    if (!out)
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_texture_create: output pointer is required");
    *out = NULL;
    if (!r || !pixels || width == 0u || height == 0u || width > 16384u || height > 16384u ||
        (linear_data != 0 && linear_data != 1))
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_texture_create: invalid renderer, pixels or dimensions");
    count = (uint64_t)width * height;
    if (count > 16777216u || count * 4u > SIZE_MAX)
        return gpu_error(M3D_ERROR_OUT_OF_RANGE, "gpu_texture_create: texture exceeds supported limits");
    rgba = (unsigned char *)malloc((size_t)count * 4u);
    if (!rgba)
        return gpu_error(M3D_ERROR_OUT_OF_MEMORY, "gpu_texture_create: pixel conversion allocation failed");
    for (i = 0; i < count; ++i) {
        uint32_t pixel = pixels[i];
        rgba[(size_t)i * 4u + 0u] = (unsigned char)((pixel >> 16) & 255u);
        rgba[(size_t)i * 4u + 1u] = (unsigned char)((pixel >> 8) & 255u);
        rgba[(size_t)i * 4u + 2u] = (unsigned char)(pixel & 255u);
        rgba[(size_t)i * 4u + 3u] = (unsigned char)((pixel >> 24) & 255u);
    }
    texture = (M3D_GpuTexture *)calloc(1, sizeof(*texture));
    if (!texture) {
        free(rgba);
        return gpu_error(M3D_ERROR_OUT_OF_MEMORY, "gpu_texture_create: allocation failed");
    }
    r->gl.GetIntegerv(M3D_GL_ACTIVE_TEXTURE, &previous_active_texture);
    r->gl.GetIntegerv(M3D_GL_TEXTURE_BINDING_2D, &previous_texture);
    r->gl.GetIntegerv(M3D_GL_UNPACK_ALIGNMENT, &previous_unpack_alignment);
    r->gl.GetIntegerv(M3D_GL_UNPACK_ROW_LENGTH, &previous_unpack_row_length);
    r->gl.GetIntegerv(M3D_GL_UNPACK_SKIP_ROWS, &previous_unpack_skip_rows);
    r->gl.GetIntegerv(M3D_GL_UNPACK_SKIP_PIXELS, &previous_unpack_skip_pixels);
    r->gl.GetIntegerv(M3D_GL_PIXEL_UNPACK_BUFFER_BINDING, &previous_unpack_buffer);
    texture->owner = r;
    texture->gl = r->gl;
    texture->width = width;
    texture->height = height;
    texture->gl.GenTextures(1, &texture->texture);
    if (!texture->texture) {
        free(rgba);
        free(texture);
        return gpu_error(M3D_ERROR_OUT_OF_MEMORY, "gpu_texture_create: OpenGL texture allocation failed");
    }
    texture->gl.BindTexture(M3D_GL_TEXTURE_2D, texture->texture);
    texture->gl.BindBuffer(M3D_GL_PIXEL_UNPACK_BUFFER, 0u);
    texture->gl.PixelStorei(M3D_GL_UNPACK_ALIGNMENT, 1);
    texture->gl.PixelStorei(M3D_GL_UNPACK_ROW_LENGTH, 0);
    texture->gl.PixelStorei(M3D_GL_UNPACK_SKIP_ROWS, 0);
    texture->gl.PixelStorei(M3D_GL_UNPACK_SKIP_PIXELS, 0);
    texture->gl.TexImage2D(M3D_GL_TEXTURE_2D, 0,
                           linear_data ? M3D_GL_RGBA8 : M3D_GL_SRGB8_ALPHA8,
                           (M3D_GLsizei)width, (M3D_GLsizei)height, 0,
                           M3D_GL_RGBA, M3D_GL_UNSIGNED_BYTE, rgba);
    texture->gl.TexParameteri(M3D_GL_TEXTURE_2D, M3D_GL_TEXTURE_MIN_FILTER, M3D_GL_LINEAR_MIPMAP_LINEAR);
    texture->gl.TexParameteri(M3D_GL_TEXTURE_2D, M3D_GL_TEXTURE_MAG_FILTER, M3D_GL_LINEAR);
    texture->gl.TexParameteri(M3D_GL_TEXTURE_2D, M3D_GL_TEXTURE_WRAP_S, M3D_GL_REPEAT);
    texture->gl.TexParameteri(M3D_GL_TEXTURE_2D, M3D_GL_TEXTURE_WRAP_T, M3D_GL_REPEAT);
    texture->gl.GenerateMipmap(M3D_GL_TEXTURE_2D);
    texture->gl.BindTexture(M3D_GL_TEXTURE_2D, (M3D_GLuint)previous_texture);
    texture->gl.PixelStorei(M3D_GL_UNPACK_ALIGNMENT, previous_unpack_alignment);
    texture->gl.PixelStorei(M3D_GL_UNPACK_ROW_LENGTH, previous_unpack_row_length);
    texture->gl.PixelStorei(M3D_GL_UNPACK_SKIP_ROWS, previous_unpack_skip_rows);
    texture->gl.PixelStorei(M3D_GL_UNPACK_SKIP_PIXELS, previous_unpack_skip_pixels);
    texture->gl.BindBuffer(M3D_GL_PIXEL_UNPACK_BUFFER, (M3D_GLuint)previous_unpack_buffer);
    texture->gl.ActiveTexture((M3D_GLenum)previous_active_texture);
    free(rgba);
    *out = texture;
    return M3D_OK;
}

void m3d_gpu_texture_destroy(M3D_GpuTexture *texture) {
    if (!texture)
        return;
    if (texture->texture)
        texture->gl.DeleteTextures(1, &texture->texture);
    free(texture);
}

static int gpu_normal_matrix(const M3D_Mat4 *model, M3D_GLfloat out[9], double *determinant_out) {
    double a = model->m[0], b = model->m[4], c = model->m[8];
    double d = model->m[1], e = model->m[5], f = model->m[9];
    double g = model->m[2], h = model->m[6], i = model->m[10];
    double cofactors[9];
    double determinant;
    unsigned row, col;
    cofactors[0] = e * i - f * h;
    cofactors[1] = f * g - d * i;
    cofactors[2] = d * h - e * g;
    cofactors[3] = c * h - b * i;
    cofactors[4] = a * i - c * g;
    cofactors[5] = b * g - a * h;
    cofactors[6] = b * f - c * e;
    cofactors[7] = c * d - a * f;
    cofactors[8] = a * e - b * d;
    determinant = a * cofactors[0] + b * cofactors[1] + c * cofactors[2];
    if (!isfinite(determinant) || fabs(determinant) < 1.0e-30)
        return 0;
    for (row = 0; row < 3u; ++row) {
        for (col = 0; col < 3u; ++col) {
            double value = cofactors[row * 3u + col] / determinant;
            if (!isfinite(value) || fabs(value) > 3.402823466e38)
                return 0;
            out[col * 3u + row] = (M3D_GLfloat)value;
        }
    }
    if (determinant_out)
        *determinant_out = determinant;
    return 1;
}

M3D_Status m3d_gpu_renderer_draw_mesh(M3D_GpuRenderer *r,
                                       const M3D_GpuMesh *mesh,
                                       const M3D_Transform *transform,
                                       const M3D_Camera *camera,
                                       const M3D_GpuMaterial *material) {
    M3D_GpuMaterial default_material;
    M3D_Mat4 model, view_projection;
    M3D_GLfloat normal_matrix[9];
    double model_determinant = 0.0;
    float point_positions[M3D_MAX_POINT_LIGHTS * 4u] = {0};
    float point_colors[M3D_MAX_POINT_LIGHTS * 4u] = {0};
    uint32_t point_count = 0, slot;
    const M3D_GpuMaterial *m = material;
    if (!r || !mesh || !transform || !camera)
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_draw_mesh: renderer, mesh, transform and camera required");
    if (!r->in_frame)
        return gpu_error(M3D_ERROR_INVALID_STATE, "gpu_renderer_draw_mesh: call begin_frame first");
    if (mesh->owner != r)
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_draw_mesh: mesh belongs to another renderer");
    if (!isfinite(transform->position.x) || !isfinite(transform->position.y) ||
        !isfinite(transform->position.z) || !isfinite(transform->rotation.x) ||
        !isfinite(transform->rotation.y) || !isfinite(transform->rotation.z) ||
        !isfinite(transform->scale.x) || !isfinite(transform->scale.y) ||
        !isfinite(transform->scale.z) || fabsf(transform->scale.x) < 1.0e-7f ||
        fabsf(transform->scale.y) < 1.0e-7f || fabsf(transform->scale.z) < 1.0e-7f)
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_draw_mesh: invalid transform");
    if (!gpu_matrix_finite(camera->view) || !gpu_matrix_finite(camera->projection) ||
        !isfinite(camera->position.x) || !isfinite(camera->position.y) || !isfinite(camera->position.z))
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_draw_mesh: invalid camera data");
    if (!m) {
        m3d_gpu_material_init(&default_material);
        m = &default_material;
    }
    if (!gpu_valid_material(m))
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_draw_mesh: invalid material values");
    if ((m->albedo_map && m->albedo_map->owner != r) ||
        (m->normal_map && m->normal_map->owner != r) ||
        (m->orm_map && m->orm_map->owner != r))
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_draw_mesh: textures belong to another renderer");
    model = m3d_transform_matrix(transform);
    if (!gpu_normal_matrix(&model, normal_matrix, &model_determinant))
        return gpu_error(M3D_ERROR_INVALID_ARGUMENT, "gpu_renderer_draw_mesh: transform produces an invalid normal matrix");
    view_projection = m3d_camera_view_projection(camera);
    for (slot = 0; slot < M3D_MAX_POINT_LIGHTS; ++slot) {
        if (r->point_light_mask & (1u << slot)) {
            const M3D_PointLight *light = &r->point_lights[slot];
            point_positions[point_count * 4u + 0u] = light->position.x;
            point_positions[point_count * 4u + 1u] = light->position.y;
            point_positions[point_count * 4u + 2u] = light->position.z;
            point_positions[point_count * 4u + 3u] = light->range;
            point_colors[point_count * 4u + 0u] = light->color.x;
            point_colors[point_count * 4u + 1u] = light->color.y;
            point_colors[point_count * 4u + 2u] = light->color.z;
            point_colors[point_count * 4u + 3u] = light->intensity;
            point_count++;
        }
    }
    r->gl.UseProgram(r->program);
    r->gl.UniformMatrix4fv(r->uniforms.model, 1, M3D_GL_FALSE, model.m);
    r->gl.UniformMatrix3fv(r->uniforms.normal_matrix, 1, M3D_GL_FALSE, normal_matrix);
    r->gl.UniformMatrix4fv(r->uniforms.view_projection, 1, M3D_GL_FALSE, view_projection.m);
    r->gl.Uniform3f(r->uniforms.camera_position, camera->position.x, camera->position.y, camera->position.z);
    r->gl.Uniform4f(r->uniforms.base_color, m->base_color.x, m->base_color.y, m->base_color.z, m->base_color.w);
    r->gl.Uniform1f(r->uniforms.roughness, m->roughness);
    r->gl.Uniform1f(r->uniforms.metallic, m->metallic);
    r->gl.Uniform1f(r->uniforms.opacity, m->opacity);
    r->gl.Uniform1f(r->uniforms.emissive, m->emissive);
    r->gl.Uniform3f(r->uniforms.emissive_color, m->emissive_color.x, m->emissive_color.y, m->emissive_color.z);
    r->gl.Uniform1f(r->uniforms.clearcoat, m->clearcoat);
    r->gl.Uniform1f(r->uniforms.sheen, m->sheen);
    r->gl.Uniform3f(r->uniforms.light_direction, r->light_direction.x, r->light_direction.y, r->light_direction.z);
    r->gl.Uniform3f(r->uniforms.light_radiance,
                    r->light_color.x * r->light_intensity,
                    r->light_color.y * r->light_intensity,
                    r->light_color.z * r->light_intensity);
    r->gl.Uniform1f(r->uniforms.ambient, r->ambient);
    r->gl.Uniform1i(r->uniforms.point_count, (M3D_GLint)point_count);
    if (point_count) {
        r->gl.Uniform4fv(r->uniforms.point_position_range, (M3D_GLsizei)point_count, point_positions);
        r->gl.Uniform4fv(r->uniforms.point_color_intensity, (M3D_GLsizei)point_count, point_colors);
    }
    r->gl.Uniform1i(r->uniforms.use_albedo, m->albedo_map != NULL);
    r->gl.Uniform1i(r->uniforms.use_normal, m->normal_map != NULL);
    r->gl.Uniform1i(r->uniforms.use_orm, m->orm_map != NULL);
    r->gl.Uniform1i(r->uniforms.albedo_map, 0);
    r->gl.Uniform1i(r->uniforms.normal_map, 1);
    r->gl.Uniform1i(r->uniforms.orm_map, 2);
    r->gl.ActiveTexture(M3D_GL_TEXTURE0);
    r->gl.BindTexture(M3D_GL_TEXTURE_2D, m->albedo_map ? m->albedo_map->texture : 0u);
    r->gl.ActiveTexture(M3D_GL_TEXTURE0 + 1u);
    r->gl.BindTexture(M3D_GL_TEXTURE_2D, m->normal_map ? m->normal_map->texture : 0u);
    r->gl.ActiveTexture(M3D_GL_TEXTURE0 + 2u);
    r->gl.BindTexture(M3D_GL_TEXTURE_2D, m->orm_map ? m->orm_map->texture : 0u);
    r->gl.FrontFace(model_determinant < 0.0 ? M3D_GL_CW : M3D_GL_CCW);
    r->gl.BindVertexArray(mesh->vao);
    r->gl.DrawElements(M3D_GL_TRIANGLES, mesh->index_count, M3D_GL_UNSIGNED_INT, NULL);
    return M3D_OK;
}
