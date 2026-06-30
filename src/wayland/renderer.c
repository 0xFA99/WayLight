#include "ivy/batcher/types.h"
#include "ivy/arena/linear.h"
#include "ivy/wayland/renderer.h"
#include "ivy/wayland/core.h"

#define STB_TRUETYPE_IMPLEMENTATION
#include "external/stb_truetype.h"

#include <GLES3/gl3.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <stddef.h>
#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>

static const char *vertexSource = R"(#version 300 es
layout(location = 0) in vec2 a_pos;
layout(location = 1) in vec4 a_color;
layout(location = 2) in vec2 a_uv;
layout(location = 3) in vec2 a_size;
layout(location = 4) in float a_radius;

out vec4  v_color;
out vec2  v_uv;
out vec2  v_size;
out float v_radius;

void main() {
    gl_Position = vec4(a_pos, 0.0, 1.0);
    v_color  = a_color;
    v_uv     = a_uv;
    v_size   = a_size;
    v_radius = a_radius;
})";

static const char *fragmentSource = R"(#version 300 es
precision mediump float;

in vec4  v_color;
in vec2  v_uv;
in vec2  v_size;
in float v_radius;

out vec4 out_color;

highp float sdRoundedBox(highp vec2 p, highp vec2 b, highp float r) {
    highp vec2 q = abs(p) - b + r;
    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r;
}

void main() {
    highp vec2  p         = (vec2(v_uv) - 0.5) * vec2(v_size);
    highp vec2  half_size = vec2(v_size) * 0.5;

    highp float px     = length(vec2(dFdx(p.x), dFdy(p.x)));
    highp float py     = length(vec2(dFdx(p.y), dFdy(p.y)));
    highp float aa_pad = max(max(px, py), 0.5);

    highp vec2  inner = half_size - aa_pad;
    highp float max_r = min(float(v_radius), min(inner.x, inner.y));
    max_r = max(max_r, 0.0);

    highp float d = sdRoundedBox(p, inner, max_r);

    float edge_softness = max(fwidth(float(d)), 0.5);
    float alpha = 1.0 - smoothstep(-edge_softness, edge_softness, float(d));

    if (alpha < 0.0039) discard;
    out_color = vec4(v_color.rgb, v_color.a * alpha);
})";

static const char *textFragmentSource = R"(#version 300 es
precision mediump float;

in vec4 v_color;
in vec2 v_uv;

out vec4 out_color;

uniform sampler2D u_texture;

void main() {
    float alpha = texture(u_texture, v_uv).r;

    if (alpha < 0.0039) discard;
    out_color = vec4(v_color.rgb, v_color.a * alpha);
})";

static u32 IvyRenderer_CompileShader(u32 type, const char *source)
{
    const u32 shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    int status;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (!status) {
        char log[512] = {0};
        glGetShaderInfoLog(shader, sizeof(log), NULL, log);
        fprintf(stderr, "Shader compile error (%s): %s\n",
            type == GL_VERTEX_SHADER ? "vertex" : "fragment", log);
    }

    return shader;
}

static u32 IvyRenderer_CreateProgram(const char *vertex, const char *fragment)
{
    const u32 vertexShader = IvyRenderer_CompileShader(GL_VERTEX_SHADER, vertex);
    const u32 fragmentShader = IvyRenderer_CompileShader(GL_FRAGMENT_SHADER, fragment);

    const u32 program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    int status;
    glGetProgramiv(program, GL_LINK_STATUS, &status);
    if (!status) {
        char log[512] = {0};
        glGetProgramInfoLog(program, sizeof(log), NULL, log);
        fprintf(stderr, "Program link error: %s\n", log);
        glDeleteProgram(program);
    }

    return program;
}

static void IvyRenderer_SetupVAO(u32 *vao, u32 *vbo)
{
    glGenVertexArrays(1, vao);
    glBindVertexArray(*vao);

    glGenBuffers(1, vbo);
    glBindBuffer(GL_ARRAY_BUFFER, *vbo);
    glBufferData(GL_ARRAY_BUFFER, IVY_RENDERER_BATCH_MAX * sizeof(IvyQuad), NULL, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(IvyQuad), (void *)offsetof(IvyQuad, rect.position));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(IvyQuad), (void *)offsetof(IvyQuad, color));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(IvyQuad), (void *)offsetof(IvyQuad, u));

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(IvyQuad), (void *)offsetof(IvyQuad, rect.size));

    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(IvyQuad), (void *)offsetof(IvyQuad, radius));
}

static bool IvyRenderer_LoadFont(IvyWaylandCore *core)
{
    static const char *paths[] = {
        "/home/mochi/.local/share/fonts/Outfit/Outfit-Regular.ttf",
    };

    int fd = -1;
    for (int i = 0; i < (int)(sizeof(paths) / sizeof(paths[0])); i++) {
        fd = open(paths[i], O_RDONLY);
        if (fd >= 0) {
            printf("Font opened: %s\n", paths[i]);
            break;
        }
    }

    if (fd < 0) {
        fprintf(stderr, "Font not found\n");
        return false;
    }

    struct stat st;
    if (fstat(fd, &st) < 0) {
        fprintf(stderr, "Failed to fstat font file\n");
        close(fd);
        return false;
    }

    const usize size = (usize)st.st_size;
    void *font_mem = mmap(NULL, size, PROT_READ, MAP_PRIVATE, fd, 0);
    close(fd);

    if (font_mem == MAP_FAILED) {
        fprintf(stderr, "Failed to mmap font file.\n");
        return false;
    }

    IvyArenaLinearSnapshot snapshot = Ivy_Arena_LinearGetSnapshot(&core->arena);

    u8 *bitmap = Ivy_Arena_LinearAlloc(&core->arena, 512 * 512);
    if (!bitmap) {
        munmap(font_mem, size);
        Ivy_Arena_LinearRestore(&core->arena, snapshot);
        return false;
    }

    const int res = stbtt_BakeFontBitmap(font_mem, 0, 18.0f, bitmap, 512, 512, 32, 96, core->renderer.font_cdata);

    munmap(font_mem, size);

    if (res <= 0) {
        fprintf(stderr, "Failed to bake font bitmap (res=%d).\n", res);
        Ivy_Arena_LinearRestore(&core->arena, snapshot);
        return false;
    }

    glGenTextures(1, &core->renderer.font_texture);
    glBindTexture(GL_TEXTURE_2D, core->renderer.font_texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 512, 512, 0, GL_RED, GL_UNSIGNED_BYTE, bitmap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    Ivy_Arena_LinearRestore(&core->arena, snapshot);

    return true;
}

void Ivy_Wayland_RendererInit(IvyWaylandCore *core)
{
    IVY_ASSERT(core != NULL, "[WARNING] IvyWaylandCore is NULL!");

    core->renderer.rect_program = IvyRenderer_CreateProgram(vertexSource, fragmentSource);
    core->renderer.text_program = IvyRenderer_CreateProgram(vertexSource, textFragmentSource);

    core->renderer.texture_loc = glGetUniformLocation(core->renderer.text_program, "u_texture");

    IvyRenderer_SetupVAO(&core->egl.vao, &core->egl.vbo);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    core->renderer.batcher.vertex_count = 0;
    core->renderer.is_dirty = true;

    IvyRenderer_LoadFont(core);

    Ivy_BatchText_Init(&core->renderer.text_batch, &core->arena, 0, core->renderer.font_cdata, core->renderer.font_texture);
    Ivy_BatchText_GpuInit(&core->renderer.text_batch);
}

void Ivy_Wayload_RendererUnload(const IvyWaylandCore *core)
{
    IVY_ASSERT(core != NULL, "[WARNING] IvyWaylandCore is NULL!");

    if (IVY_LIKELY(core->renderer.font_texture)) glDeleteTextures(1, &core->renderer.font_texture);
    if (IVY_LIKELY(core->renderer.rect_program)) glDeleteProgram(core->renderer.rect_program);
    if (IVY_LIKELY(core->renderer.text_program)) glDeleteProgram(core->renderer.text_program);

    glDeleteBuffers(1, &core->egl.vbo);
    glDeleteVertexArrays(1, &core->egl.vao);

    Ivy_BatchText_Destroy((struct IvyBatchText *)&core->renderer.text_batch);
}

u32 Ivy_Wayland_RendererRegisterQuad(IvyWaylandCore *core, IvyRectangle rect, float radius, float width, float height)
{
    IvyBatcher *batcher = &core->renderer.batcher;
    const u32 vertexId = batcher->vertex_count;

    batcher->vertex_count += 6;
    Ivy_Wayland_RendererUpdateQuad(core, rect, 0x00000000, radius, vertexId, width, height);

    return vertexId;
}

void Ivy_Wayland_RendererUpdateQuad(IvyWaylandCore *core, IvyRectangle rect, u32 color, float radius, u32 id, u32 width, u32 height)
{
    IvyBatcher *batcher = &core->renderer.batcher;
    if (IVY_UNLIKELY(id == 0xFFFFFFFF || id + 6 > batcher->vertex_count)) return;

    const float w = (float)width;
    const float h = (float)height;

    const float nx0 = (rect.position.x / w) * 2.0f - 1.0f;
    const float nx1 = ((rect.position.x + rect.size.width) / w) * 2.0f - 1.0f;
    const float ny0 = 1.0f - (rect.position.y / h) * 2.0f;
    const float ny1 = 1.0f - ((rect.position.y + rect.size.height) / h) * 2.0f;

    IvyQuad *dst = &batcher->vertex_buffer[id];
    dst[0] = (IvyQuad){ .rect = {{nx0, ny0}, {rect.size.width, rect.size.height}}, .color = color, .u = 0.f, .v = 0.f, .radius = radius }; /* TL */
    dst[1] = (IvyQuad){ .rect = {{nx0, ny1}, {rect.size.width, rect.size.height}}, .color = color, .u = 0.f, .v = 1.f, .radius = radius }; /* BL */
    dst[2] = (IvyQuad){ .rect = {{nx1, ny0}, {rect.size.width, rect.size.height}}, .color = color, .u = 1.f, .v = 0.f, .radius = radius }; /* TR */
    dst[3] = (IvyQuad){ .rect = {{nx1, ny0}, {rect.size.width, rect.size.height}}, .color = color, .u = 1.f, .v = 0.f, .radius = radius }; /* TR */
    dst[4] = (IvyQuad){ .rect = {{nx0, ny1}, {rect.size.width, rect.size.height}}, .color = color, .u = 0.f, .v = 1.f, .radius = radius }; /* BL */
    dst[5] = (IvyQuad){ .rect = {{nx1, ny1}, {rect.size.width, rect.size.height}}, .color = color, .u = 1.f, .v = 1.f, .radius = radius }; /* BR */

    core->renderer.is_dirty = true;
}

u32 Ivy_Wayland_RendererRegisterText(IvyWaylandCore *core, const char *text, float x, float y, u32 max_len, float width, float height)
{
    return Ivy_BatchText_Push(&core->renderer.text_batch, text, x, y, 0x00000000, max_len, width, height);
}

void Ivy_Wayland_RendererUpdateText(IvyWaylandCore *core, const char *text, float x, float y, u32 color, u32 id, u32 max_len, float width, float height)
{
    Ivy_BatchText_Update(&core->renderer.text_batch, id, text, x, y, color, max_len, width, height);
}