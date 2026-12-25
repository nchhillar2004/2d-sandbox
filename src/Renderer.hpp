#pragma once
#include <SDL3/SDL.h>

enum Sprite {
    WHITE,
    GLOW,
    KNIGHT,
    BONES,
    WING,
    IMP,
    MAGE,
    RIB,
    WYRM,
    TOMB,
    PILLAR,
    FLAME,
    SHARD,
    SWORD,
    SPARK,
    FLOOR,
    OAK,
    FIR,
    CRAG,
    BRICK,
    COFFER,
    LOOTED,
    PENNANT,
    SENTRY,
    ARCH,
    BOTTLE,
    BOW,
    LOGS,
    ALLY,
    AXE,
    FONT = 256
};

class Renderer
{
  public:
    float width = 960, height = 540;

    bool init();
    void resize(int w, int h);
    void flush();
    void close();

    void rect(float x, float y, float w, float h, unsigned color, int alpha = 255);
    void image(int id, float x, float y, float size, unsigned color = 0xffffff, int alpha = 255,
               float angle = 0);
    void line(float x, float y, float endX, float endY, float thickness, unsigned color,
              int alpha = 255);
    void text(float x, float y, const char *str, float size, unsigned color);
    float measure(const char *str, float size);
    void center(float x, float y, const char *str, float size, unsigned color);
    void right(float x, float y, const char *str, float size, unsigned color);
    void transform(float scale, float x, float y);

  private:
    struct Quad {
        float x, y, w, h;
        float angle, tile;
        Uint8 r, g, b, a;
    };

    static constexpr int capacity = 32768;
    Quad *batch = nullptr;
    int count = 0;
    unsigned program = 0, vao = 0, buffer = 0, atlas = 0;

    float scale_ = 1, offsetX_ = 0, offsetY_ = 0;
    unsigned fontAtlas = 0;
    float advance[128] = {};
    float fontHeight = 0;

    bool makeFont();
    void makeAtlas();
    void add(float x, float y, float w, float h, float angle, int id, unsigned color, int alpha);
};
