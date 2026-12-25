#include "Game.hpp"
#include <math.h>

static const unsigned surface[] = {0x335448, 0x213f3e, 0x49405c, 0xa17a59,
                                   0x164263, 0x745043, 0x4b4152, 0x724036};

void Game::drawTile(int x, int y, float sx, float sy, Tile t)
{
    Renderer &r = draw_;
    unsigned n = land_.hash(x, y);
    int g = t.ground;
    r.rect(sx, sy, unit, unit, surface[g]);
    if (g == PLANK || g == COURT) {
        int count = g == PLANK ? 4 : 2;
        for (int i = 0; i < count; i++) {
            float top = sy + unit * i / count;
            r.rect(sx, top, unit, 1, 0x241c2b, 198);
            r.rect(sx, top + 1, unit, 1, g == PLANK ? 0xe69660 : 0xa498ac, 89);
            r.rect(sx + ((i % 2) * 13), top, 1, unit / count, 0x130f21, 170);
            r.rect(sx + 3 + (n >> (i * 4)) % 14, top + 3, 7, 1, 0x190e24, 91);
        }
        r.rect(sx, sy, unit, unit, 0x130f21, n % 38);
        if (g == COURT && n % 6 == 0) {
            for (int i = 0; i < 5; i++)
                r.rect(sx + 6 + 2 * i, sy + 4 + 2 * i, 2 + i % 3, 2, 0x272032);
            r.rect(sx + 8, sy + 8, 3, 2, 0x31263d);
        }
        if (land_.at(x, y - 1).object == WALL) r.rect(sx, sy, unit, 6, 0x140c20, 118);
        return;
    }
    if (g == WATER) {
        r.rect(sx, sy, unit, unit, 0x08143d, n % 41);
        float ripple = sinf(clock_ * 2 + x * 2 + y);
        r.rect(sx + 5 + ripple * 4, sy + 5 + n % 16, 5 + n % 10, 1.4f, 0x64cee5,
               92 + int(55 * ripple));
        if (n % 5 == 0) r.rect(sx + 6, sy + 8, 4, 1, 0x9df7fa, 157);
        if (land_.at(x - 1, y).ground != WATER) r.rect(sx, sy, 3, unit, 0x62ccca, 145);
        if (land_.at(x + 1, y).ground != WATER) r.rect(sx + unit - 3, sy, 3, unit, 0x62ccca, 145);
        if (land_.at(x, y - 1).ground != WATER) r.rect(sx, sy, unit, 3, 0x62ccca, 145);
        if (land_.at(x, y + 1).ground != WATER) r.rect(sx, sy + unit - 3, unit, 3, 0x62ccca, 145);
        return;
    }
    // Broken up edges and clumps keep grass, dirt and gravel off the grid.
    for (int i = 0; i < 7; i++) {
        n = 1664525u * n + 1013904223u;
        int u = (n >> 8) % 24, v = (n >> 16) % 24;
        r.rect(sx + u, sy + v, 2 + n % 5, 2, n % 2 ? 0x110e21 : 0xffd694, 32 + n % 29);
    }
    if (g <= HEATH && n % 3) {
        float a = sx + 5 + n % 15, b = sy + 6 + (n / 23) % 17;
        r.rect(a - 3, b, 9, 2, 0x11242a, 155);
        unsigned leaf = g == HEATH ? 0xa5648c : g == PINEWOOD ? 0x337763 : 0x669352;
        r.rect(a, b - 5, 2, 6, leaf);
        r.rect(a - 3, b - 2, 2, 3, leaf);
        r.rect(a + 3, b - 3, 2, 4, leaf);
        if (n % 13 == 1) r.rect(a, b - 6, 3, 3, g == HEATH ? 0xf484fc : 0xffc455);
    }
    // Use the same edge on both sides of a tile boundary.
    for (int i = -1; i <= 1; i += 2) {
        int side = land_.at(x + i, y).ground, across = land_.at(x, y + i).ground;
        bool edge = side < g && side <= SAND;
        bool bank = across < g && across <= SAND;
        if (!edge && !bank) continue;
        for (int k = 0; k < unit; k += 3) {
            int length = 1 + int((n >> (k % 19)) % 6);
            if (edge)
                r.rect(sx + (i > 0 ? unit - length : 0), sy + k, length, SDL_min(3, unit - k),
                       surface[side], 198);
            if (bank)
                r.rect(sx + k, sy + (i > 0 ? unit - length : 0), SDL_min(3, unit - k), length,
                       surface[across], 198);
        }
    }
}

void Game::drawObject(int x, int y, float sx, float sy, Tile t)
{
    Renderer &r = draw_;
    int o = t.object;
    if (o == EMPTY) return;
    unsigned n = land_.hash(x, y);
    float u = sx + unit / 2, v = sy + unit * .5f;
    r.image(GLOW, u, v + 8, 62, 0x080615, 220);
    r.rect(u - 10, v + 5, 20, 5, 0x0c0b16, 130);
    switch (o) {
    case TREE: {
        float height = 44 + n % 19;
        bool fir = t.ground == PINEWOOD || n % 3 == 0;
        unsigned tint = t.ground == HEATH ? 0xff85c8 : n % 3 == 1 ? 0xd1ffec : 0xffdbac;
        bool behind = fabsf(run_.player.x - x - .5f) < 1.1f && run_.player.y < y + .55f &&
                      run_.player.y > y - 1.4f;
        r.image(fir ? FIR : OAK, u, v + 10 - height / 2, height, tint, behind ? 100 : 255);
        break;
    }
    case BOULDER:
        r.image(CRAG, u, v + 6, 36);
        break;
    case RUBBLE:
        r.image(CRAG, u - 4, v + 7, 22, 0xcab9cf);
        r.rect(u - 10, v + 5, 10, 4, 0x796a79);
        r.rect(u - 10, v + 4, 10, 1, 0xc9afa6);
        r.image(CRAG, u + 7, v + 12, 14);
        r.rect(u - 8, v - 5, 13, 4, 0x887083);
        if (tool_ == 2) r.image(SPARK, u, v - 8, 10 + 2 * sinf(clock_ * 5), 0xffcc68);
        break;
    case WALL:
        r.image(BRICK, u, v, unit);
        r.rect(sx, sy - 8, unit, 11, 0x31283f);
        r.rect(sx, sy - 7, unit, 6, 0x98869a);
        for (int i = 0; i < 2; i++) {
            r.rect(sx + i * 13, sy - 13, 10, 12, 0x241b32);
            r.rect(sx + i * 13 + 1, sy - 12, 8, 9, 0x756780);
            r.rect(sx + i * 13 + 1, sy - 12, 8, 3, 0xc7b5ad);
        }
        if (n % 4 == 0) r.rect(sx + 6, sy + 5, 4, 5, 0x130f1e);
        break;
    case GATE:
        r.image(ARCH, u, v - 6, 36);
        break;
    case TOWER:
        r.image(SENTRY, u, v - 11, 45);
        r.image(GLOW, u, v - 25, 44, 0xffad30, 141);
        break;
    case CHEST:
    case OPEN_CHEST:
        if (o == CHEST) r.image(GLOW, u, v, 63, 0xffa22e, 178);
        r.image(o == CHEST ? COFFER : LOOTED, u, v + 2, 32);
        if (o == CHEST) r.image(SPARK, u + 9, v - 8, 9 + 4 * sinf(clock_ * 4), 0xffec81);
        break;
    case FIREPIT:
        r.image(CRAG, u, v + 9, 27);
        r.line(u - 7, v + 6, u + 7, v + 1, 4, 0x46232b);
        r.line(u - 7, v + 1, u + 7, v + 6, 4, 0x853733);
        r.image(GLOW, u, v - 3, 132, 0xff5917, 204);
        r.image(FLAME, u, v - 2, 34 + 4 * sinf(clock_ * 13 + x));
        for (int i = 0; i < 7; i++) {
            float h = fmodf(clock_ * 19 + i * 7, 34);
            r.rect(u + 4 * sinf(i + h * .2f), v - 9 - h, 2, 2, 0xffbc49, 240 - int(6 * h));
        }
        break;
    case BANNER:
        r.image(PENNANT, u, v - 10, 39);
        break;
    case BEACON:
    case LIT: {
        bool active = int(run_.safe.x) == x && int(run_.safe.y) == y + 2;
        unsigned c = active ? 0x54fff1 : o == LIT ? 0x6cc7ff : 0xc27aff;
        r.image(PILLAR, u, v, 23);
        r.rect(u - 6, v - 13, 12, 2, c);
        float h = v - 23 + 2 * sinf(clock_ * 2);
        r.image(GLOW, u, h, 106, c, 198);
        r.image(WHITE, u, h, 15, 0x1e2649, 255, .7854f);
        r.image(WHITE, u, h, 12, c, 255, .7854f);
        r.image(SPARK, u, h, 20, 0xffffff);
        for (int i = 0; i < 10; i++) {
            float a = clock_ * .65f + i * .628f;
            r.image(WHITE, u + cosf(a) * 21, v + 7 + sinf(a) * 6, 2, c, 188, .785f);
        }
        break;
    }
    case HEALER:
    case SMITH:
    case CAPTIVE: {
        Look look;
        look.option[BODY] = o == HEALER;
        look.option[HAIR] = o == HEALER ? 5 : 1;
        look.option[HAIR_COLOR] = o == SMITH ? 1 : o == HEALER ? 3 : 5;
        look.option[OUTFIT] = o == SMITH ? 2 : o == HEALER ? 5 : 1;
        look.option[BEARD] = o == SMITH ? 2 : 0;
        look.option[SCARF] = o == HEALER ? 3 : 1;
        drawLook(u, v - 7, 1, look, -2);
        if (o == CAPTIVE) {
            for (int i = -1; i <= 1; i++)
                r.rect(u + 8 * i, v - 21, 3, 30, 0x474054);
            r.rect(u - 11, v - 15, 23, 3, 0x9d8b74);
        }
        const char *name = o == SMITH ? "Quartermaster" : o == HEALER ? "Healer" : "Help!";
        float width = r.measure(name, 8) + 7;
        r.rect(u - width / 2, v - 39, width, 12, 0x0b0b17, 209);
        r.center(u, v - 33, name, 8, o == CAPTIVE ? 0xffce68 : 0xffe6b7);
        break;
    }
    }
}

void Game::drawWorld()
{
    Renderer &r = draw_;
    Point p = run_.player;
    float cx = r.width / 2, cy = r.height / 2;
    int left = int(p.x) - int(cx / unit) - 3, top = int(p.y) - int(cy / unit) - 3;
    int right = int(p.x) + int(cx / unit) + 3, bottom = int(p.y) + int(cy / unit) + 3;
    float ox = roundf(cx - p.x * unit), oy = roundf(cy - p.y * unit);
    for (int y = top; y <= bottom; y++) {
        for (int x = left; x <= right; x++) {
            float sx = ox + x * unit, sy = oy + y * unit;
            if (x < 0 || y < 0 || x >= land_.size || y >= land_.size)
                r.rect(sx, sy, unit, unit, 0x0d1020);
            else
                drawTile(x, y, sx, sy, land_.at(x, y));
        }
    }
    for (int y = top; y <= bottom; y++) {
        for (int x = left; x <= right; x++)
            drawObject(x, y, ox + x * unit, oy + y * unit, land_.at(x, y));
        for (int i = 0; i < run_.guards; i++) {
            Point g = squad_[i];
            if (int(g.y) != y || fabsf(g.x - p.x) > 22) continue;
            float x = ox + g.x * unit, v = oy + g.y * unit;
            r.rect(x - 9, v + 6, 18, 4, 0x09081a, 160);
            r.image(ALLY, x, v - 4 + sinf(clock_ * 3 + i), 26);
            r.image(SWORD, x + 11, v - 4, 18, 0xffde95, 255, .38f);
        }
        for (Monster &m : foes_) {
            if (int(m.pos.y) != y || (m.hp <= 0 && m.flash <= 0)) continue;
            float x = ox + m.pos.x * unit, v = oy + m.pos.y * unit;
            if (m.hp > 0) {
                r.image(m.kind == 0   ? BONES
                        : m.kind == 1 ? MAGE
                                      : IMP,
                        x, v - 6 + 2 * sinf(clock_ * 6), 28 + m.kind * 4);
                r.rect(x - 10, v - 27, 20, 2, 0x230e20);
                r.rect(x - 10, v - 27,
                       20 * m.hp / ((55 + 22 * m.kind) * modes[current_.difficulty].enemy), 2,
                       0xff4455);
            }
            if (m.flash > 0) {
                r.image(GLOW, x, v, 67, 0xff6321, 170);
                r.image(SPARK, x, v, 140 * m.flash, 0xfff48b);
                if (effects_ > 0)
                    for (int k = 0; k < 9; k++) {
                        float d = 6 + (.17f - m.flash) * (120 + k * 10);
                        r.rect(x + d * cosf(k * 2.1f), v + d * sinf(k * 2.1f), 3, 3,
                               k % 2 ? 0xff8544 : 0xffeb86);
                    }
                if (damageText_) {
                    char label[24];
                    SDL_snprintf(label, sizeof(label), "%d", m.lastHit);
                    r.center(x, v - 42 + 50 * m.flash, label, 11, 0xffe68c);
                }
            }
        }
        if (y == int(p.y)) {
            r.rect(cx - 10, cy + 7, 20, 5, 0x080714, 160);
            r.image(GLOW, cx, cy, 65, 0xffab44, 72);
            drawCharacter(cx, cy - 7, 1.15f, character_);
            Point m = pointer();
            float a = atan2f(m.y - p.y, m.x - p.x);
            if (tool_ < 2)
                r.image(tool_ ? BOW : SWORD, cx + cosf(a) * 15, cy - 4 + sinf(a) * 14, 23, 0xffffff,
                        255, a + (tool_ ? 0 : 1.57f));
        }
    }
    for (const Trail &t : trails_)
        if (t.timer > 0) {
            float x = ox + t.start.x * unit, y = oy + t.start.y * unit - 6;
            float u = ox + t.end.x * unit, v = oy + t.end.y * unit - 6;
            r.line(x, y, u, v, 6, t.color, int(t.timer * 840));
            r.line(x, y, u, v, 2, t.color, int(t.timer * 1800));
            r.image(SPARK, u, v, 20, t.color);
        }
    if (hurtTime_ > .55f) r.rect(0, 0, r.width, r.height, 0xe53937, int(300 * (hurtTime_ - .55f)));
    drawHud();
}
