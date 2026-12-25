#include "Renderer.hpp"
#include <glad/glad.h>
#include <math.h>
#include <stddef.h>

// One instance per quad. The shader creates its four corners.
static const char *vertex = R"(
#version 330 core
layout(location=0) in vec4 box;
layout(location=1) in vec2 info;
layout(location=2) in vec4 tint;
uniform vec2 screen;
out vec2 uv;
flat out int isText;
out vec4 color;
void main() {
    vec2 q = vec2(gl_VertexID & 1, gl_VertexID >> 1);
    float c = cos(info.x), s = sin(info.x);
    vec2 p = box.xy + mat2(c,s,-s,c) * ((q-0.5) * box.zw);
    gl_Position = vec4(p/screen*vec2(2,-2)+vec2(-1,1),0,1);
    isText = info.y >= 256 ? 1 : 0;
    float tile = mod(info.y,256);
    vec2 cell = vec2(mod(tile,16), floor(tile/16));
    uv = (cell + clamp(q,0.001,0.999)) / 16.0;
    color = tint;
})";

static const char *fragment = R"(
#version 330 core
uniform sampler2D sheet;
uniform sampler2D letters;
flat in int isText;
in vec2 uv;
in vec4 color;
out vec4 pixel;
void main() {
    if (isText == 1) pixel = vec4(color.rgb,texture(letters,uv).r * color.a);
    else pixel = texture(sheet,uv) * color;
})";

static unsigned compile(unsigned type, const char *code)
{
    unsigned shader = glCreateShader(type);
    glShaderSource(shader, 1, &code, nullptr);
    glCompileShader(shader);
    int ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        SDL_Log("%s", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool Renderer::init()
{
    unsigned vs = compile(GL_VERTEX_SHADER, vertex);
    unsigned fs = compile(GL_FRAGMENT_SHADER, fragment);
    if (!vs || !fs) {
        glDeleteShader(vs);
        glDeleteShader(fs);
        return false;
    }
    program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    int ok;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) return false;
    glUseProgram(program);

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, sizeof(Quad), nullptr);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Quad), (void *)offsetof(Quad, angle));
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Quad), (void *)offsetof(Quad, r));
    for (int i = 0; i < 3; i++) {
        glEnableVertexAttribArray(i);
        glVertexAttribDivisor(i, 1);
    }
    batch = new Quad[capacity];
    makeAtlas();
    glActiveTexture(GL_TEXTURE1);
    bool loaded = makeFont();
    glActiveTexture(GL_TEXTURE0);
    if (!loaded) return false;
    glUniform1i(glGetUniformLocation(program, "letters"), 1);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    return glGetError() == GL_NO_ERROR;
}

void Renderer::resize(int w, int h)
{
    float scale = SDL_min(w / 960.f, h / 540.f);
    width = w / scale;
    height = h / scale;
    glViewport(0, 0, w, h);
    glUniform2f(glGetUniformLocation(program, "screen"), width, height);
}

void Renderer::flush()
{
    glBufferData(GL_ARRAY_BUFFER, count * sizeof(Quad), batch, GL_STREAM_DRAW);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, count);
    count = 0;
}

void Renderer::close()
{
    delete[] batch;
    glDeleteTextures(1, &atlas);
    glDeleteTextures(1, &fontAtlas);
    glDeleteBuffers(1, &buffer);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(program);
}

void Renderer::add(float x, float y, float w, float h, float angle, int id, unsigned color,
                   int alpha)
{
    x = x * scale_ + offsetX_;
    y = y * scale_ + offsetY_;
    w *= scale_;
    h *= scale_;
    if (count == capacity) flush();
    batch[count++] = {
        x,           y, w, h, angle, float(id), Uint8(color >> 16), Uint8(color >> 8), Uint8(color),
        Uint8(alpha)};
}

void Renderer::rect(float x, float y, float w, float h, unsigned color, int alpha)
{
    add(x + w / 2, y + h / 2, w, h, 0, WHITE, color, alpha);
}

void Renderer::image(int id, float x, float y, float size, unsigned color, int alpha, float angle)
{
    add(x, y, size, size, angle, id, color, alpha);
}

void Renderer::line(float x, float y, float endX, float endY, float thickness, unsigned color,
                    int alpha)
{
    float dx = endX - x, dy = endY - y;
    add((x + endX) / 2, (y + endY) / 2, sqrtf(dx * dx + dy * dy), thickness, atan2f(dy, dx), WHITE,
        color, alpha);
}

void Renderer::transform(float scale, float x, float y)
{
    scale_ = scale;
    offsetX_ = x;
    offsetY_ = y;
}
