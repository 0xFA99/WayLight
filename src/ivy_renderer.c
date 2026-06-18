#include "ivy_renderer.h"
#include <stddef.h>
#include <stdio.h>

static GLuint Ivy_EGL_CreateShader(void)
{
    const char* vertex_source =
        "#version 300 es\n"
        "layout(location = 0) in vec2 posisi;\n"
        "layout(location = 1) in vec4 warna_in;\n"
        "layout(location = 2) in vec2 uv_in;\n"
        "out vec4 warna_frag;\n"
        "out vec2 uv_frag;\n"
        "void main() {\n"
        "    gl_Position = vec4(posisi, 0.0, 1.0);\n"
        "    warna_frag = warna_in;\n"
        "    uv_frag = uv_in;\n"
        "}\n";

    const char* fragment_source =
        "#version 300 es\n"
        "precision mediump float;\n"
        "in vec4 warna_frag;\n"
        "in vec2 uv_frag;\n"
        "out vec4 warna_akhir;\n"
        "\n"
        "uniform vec2 u_size;\n"
        "uniform float u_radius;\n"
        "\n"
        "float sdRoundedBox(vec2 p, vec2 b, float r) {\n"
        "    vec2 q = abs(p) - b + r;\n"
        "    return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - r;\n"
        "}\n"
        "\n"
        "void main() {\n"
        "    vec2 half_size = u_size * 0.5;\n"
        "    vec2 p = (uv_frag - 0.5) * u_size;\n"
        "    \n"
        "    float distance = sdRoundedBox(p, half_size, u_radius);\n"
        "    \n"
        "    float delta = fwidth(distance);\n"
        "    float alpha = 1.0 - smoothstep(-delta, delta, distance);\n"
        "    \n"
        "    warna_akhir = vec4(warna_frag.rgb, warna_frag.a * alpha);\n"
        "}\n";

    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vertex_source, NULL);
    glCompileShader(vs);

    GLint status;
    glGetShaderiv(vs, GL_COMPILE_STATUS, &status);
    if (!status) {
        char log[512];
        glGetShaderInfoLog(vs, 512, NULL, log);
        fprintf(stderr, "VS compile error: %s\n", log);
    }

    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fragment_source, NULL);
    glCompileShader(fs);

    glGetShaderiv(fs, GL_COMPILE_STATUS, &status);
    if (!status) {
        char log[512];
        glGetShaderInfoLog(fs, 512, NULL, log);
        fprintf(stderr, "FS compile error: %s\n", log);
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    glDeleteShader(vs);
    glDeleteShader(fs);
    return program;
}

bool Ivy_Renderer_Init(struct AppState *state)
{
    GLuint program = Ivy_EGL_CreateShader();
    if (!program) {
        return false;
    }
    glUseProgram(program);

    // --- Create VAO ---
    glGenVertexArrays(1, &state->vao);
    glBindVertexArray(state->vao);

    // --- Create VBO ---
    glGenBuffers(1, &state->vbo);
    glBindBuffer(GL_ARRAY_BUFFER, state->vbo);
    glBufferData(GL_ARRAY_BUFFER, 6 * sizeof(struct IvyVertex), NULL, GL_DYNAMIC_DRAW);

    // Attrib Position (0)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(struct IvyVertex), (void *)offsetof(struct IvyVertex, x));

    // Attrib Color (1)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(struct IvyVertex), (void *)offsetof(struct IvyVertex, r));

    // Attrib UV (2)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(struct IvyVertex), (void *)offsetof(struct IvyVertex, u));

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    return true;
}

void Ivy_DrawRectangle(struct AppState *state,
                        float x, float y, float width, float height,
                        float radius, float r, float g, float b, float a)
{
    GLuint program;
    glGetIntegerv(GL_CURRENT_PROGRAM, (GLint*)&program);

    GLint u_size_loc = glGetUniformLocation(program, "u_size");
    GLint u_radius_loc = glGetUniformLocation(program, "u_radius");

    glUniform2f(u_size_loc, width, height);
    glUniform1f(u_radius_loc, radius);

    float nx1 = (x / state->width) * 2.0f - 1.0f;
    float ny1 = 1.0f - (y / state->height) * 2.0f;
    float nx2 = ((x + width) / state->width) * 2.0f - 1.0f;
    float ny2 = 1.0f - ((y + height) / state->height) * 2.0f;

    struct IvyVertex vertices[6] = {
        { nx1, ny1, r, g, b, a, 0.0f, 0.0f }, // Top-Left
        { nx1, ny2, r, g, b, a, 0.0f, 1.0f }, // Bottom-Left
        { nx2, ny2, r, g, b, a, 1.0f, 1.0f }, // Bottom-Right

        { nx1, ny1, r, g, b, a, 0.0f, 0.0f }, // Top-Left
        { nx2, ny2, r, g, b, a, 1.0f, 1.0f }, // Bottom-Right
        { nx2, ny1, r, g, b, a, 1.0f, 0.0f }  // Top-Right
    };

    glBindBuffer(GL_ARRAY_BUFFER, state->vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);

    glBindVertexArray(state->vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

void Ivy_Frame_Render(struct AppState *state)
{
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    Ivy_DrawRectangle(state, 0, 0, state->width, 40, 0.0f, 0.14f, 0.16f, 0.19f, 1.0f);

    Ivy_DrawRectangle(state, 30, 70, 320, 140, 16.0f, 0.18f, 0.20f, 0.25f, 1.0f);

    Ivy_DrawRectangle(state, 170, 120, 40, 40, 20.0f, 0.26f, 0.63f, 0.96f, 1.0f);

    float bx = 400.0f;
    float by = 70.0f;
    float bw = 150.0f;
    float bh = 140.0f;

    float r = 0.6f, g = 0.2f, b = 0.2f;

    if (state->mouse_x >= bx && state->mouse_x <= (bx + bw) && state->mouse_y >= by && state->mouse_y <= (by + bh))
    {
        if (state->mouse_pressed) {
            r = 0.2f; g = 0.8f; b = 0.2f;
        }
        else {
            r = 0.9f; g = 0.3f; b = 0.3f;
        }
    }

    Ivy_DrawRectangle(state, bx, by, bw, bh, 12.0f, r, g, b, 1.0f);

    eglSwapBuffers(state->egl_display, state->egl_surface);
}

void Ivy_Renderer_Cleanup(struct AppState *state)
{
    glDeleteBuffers(1, &state->vbo);
    glDeleteVertexArrays(1, &state->vao);
}
