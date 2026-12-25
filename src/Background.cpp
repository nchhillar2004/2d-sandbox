#include "Game.hpp"
#include <math.h>

static constexpr float circle = 6.2831853f;

// A local seed keeps the stone floor and enemy positions stable across frames.
static int randomInt(Uint32 &seed, int limit)
{
    seed = 1664525u * seed + 1013904223u;
    return int((seed >> 8) % limit);
}

// Keep the home character inside the original clearing.
void Game::movePlayer(float dx, float dy, float dt)
{
    moving_ = false;
    if (screen_ != HOME) return;
    float distance = hypotf(dx, dy);
    if (distance == 0) return;
    float step = dt * 120.f / distance;
    float x = SDL_clamp(offsetX_ + step * dx, -79.f, 79.f);
    float y = SDL_clamp(offsetY_ + step * dy, -68.f, 68.f);
    float moved = hypotf(x - offsetX_, y - offsetY_);
    if (moved == 0) return;
    moving_ = true;
    if (x != offsetX_) facingLeft_ = x < offsetX_;
    stepPhase_ += moved * .12f;
    offsetX_ = x;
    offsetY_ = y;
    if (mouseX_ > menuX() + 212 * uiScale())
        aim_ = atan2f(mouseY_ - playerY(), mouseX_ - playerX());
}

void Game::fire()
{
    play(SHOT);
    originX_ = playerX();
    originY_ = playerY();
    direction_ = aim_;
    shot_ = .38f;
    lastReach_ = 0;
    volley_++;
}

// Three piercing rays. Sweep the distance travelled since the last frame
// so that fast shots also hit small targets at low frame rates.
bool Game::strike(Enemy &e, float x, float y, float radius)
{
    if (shot_ <= 0 || e.hp <= 0 || e.lastShot == volley_) return false;
    x -= originX_;
    y -= originY_;
    float reach = (.39f - shot_) * 1700;
    for (int i = -1; i <= 1; i++) {
        float a = direction_ + i * .095f;
        float dx = cosf(a), dy = sinf(a);
        float along = SDL_clamp(x * dx + y * dy, lastReach_, reach);
        float u = x - along * dx, v = y - along * dy;
        if (u * u + v * v > radius * radius) continue;
        e.lastShot = volley_;
        e.hitTime = clock_;
        e.hitX = originX_ + along * dx;
        e.hitY = originY_ + along * dy;
        e.angle = a;
        e.hp = SDL_max(0, e.hp - e.damage);
        if (&e == &boss_)
            play(e.hp ? BOSS_HIT : BOSS_DOWN);
        else
            play(e.hp ? HIT : BREAK);
        return true;
    }
    return false;
}

void Game::impact(const Enemy &e, bool boss)
{
    float x = e.hitX, y = e.hitY;
    float age = clock_ - e.hitTime;
    if (age > .55f) return;
    bool dead = e.hp == 0;
    float scale = boss ? 2.f : 1.f;
    if (age < .13f) {
        draw_.image(GLOW, x, y, 65 * scale, 0xff521d, 165);
        draw_.image(SPARK, x, y, 31 * scale, 0xffedad, 235);
    }
    // Short directional sparks on every hit, including non-lethal ones.
    if (age < .22f && effects_ > 0) {
        float progress = age / .22f;
        int rays = effects_ == 1 ? 7 : 13;
        for (int i = 0; i < rays; i++) {
            float a = e.angle + (i - rays / 2) * .38f;
            float d = (6 + progress * (26 + i % 4 * 6)) * scale;
            float length = (1 - progress) * (8 + i % 3 * 4) * scale;
            float dx = cosf(a), dy = sinf(a);
            draw_.line(x + d * dx, y + d * dy, x + (d + length) * dx, y + (d + length) * dy,
                       2 * scale, i % 2 ? 0xff942f : 0xfff2bd, int(255 * (1 - progress)));
        }
    }
    if (dead && effects_ > 0) {
        int count = effects_ == 1 ? 10 : 20;
        for (int i = 0; i < count; i++) {
            float a = i * circle / count;
            float d = age * (34 + (i % 4) * 23) * scale;
            float fall = age * age * 95;
            draw_.rect(x + d * cosf(a), y + d * sinf(a) + fall, 3, 3, i % 2 ? 0xffb251 : 0xe182ff,
                       int(250 - age * 430));
        }
    }
    if (damageText_) {
        char number[12];
        SDL_snprintf(number, sizeof(number), "%d", e.damage);
        draw_.center(x, y - 13 * scale - age * 28, number, 10, 0xffdc73);
    }
}

void Game::drawBattle()
{
    Renderer &r = draw_;
    float t = clock_, w = r.width, h = r.height;
    float px = playerX(), py = playerY();
    Uint32 seed = 431;

    r.rect(0, 0, w, h, 0x120f24);
    for (int y = 0; y < h + 25; y += 24) {
        for (int x = 0; x < w + 40; x += 24) {
            int shade = 166 + randomInt(seed, 82);
            r.image(FLOOR, x + (y % 48 ? 12 : 0), y, 24, 0x010101 * shade);
        }
    }
    for (int i = 0; i < 1300; i++) {
        int x = randomInt(seed, int(w)), y = randomInt(seed, int(h));
        int size = 1 + randomInt(seed, 5);
        r.rect(x, y, size * 2, size, i % 2 ? 0x0e0b21 : 0x584578, 80);
    }

    // Ruins and braziers.
    for (int i = 0; i < 42; i++) {
        float x = randomInt(seed, int(w)), y = randomInt(seed, int(h));
        if (hypotf(x - w * .66f, y - h * .56f) < 144) continue;
        r.image(i % 4 ? TOMB : PILLAR, x, y, i % 4 ? 32 : 54, 0xaca4cf);
        if (i % 4 == 0) {
            r.image(GLOW, x, y - 23, 118, 0xff4811, 164);
            r.image(FLAME, x, y - 23, 32 + 5 * sinf(t * 11 + i));
        }
    }

    float reach = (.39f - shot_) * 1700;
    // A ring of approaching enemies around the clearing.
    for (int i = 0; i < 288; i++) {
        float x = randomInt(seed, int(w)), y = randomInt(seed, int(h));
        x += sinf(t * .64f + i) * 13;
        y += cosf(t * .8f + i) * 9;
        if (x < w * .32f || hypotf(x - w * .66f, y - h * .56f) < 119) continue;
        int id = i % 9 == 0 ? IMP : i % 5 == 0 ? MAGE : i % 4 == 0 ? WING : BONES;
        float size = id == IMP ? 41 : id == WING ? 23 : 26;
        Enemy &e = crowd_[i];
        if (e.hp < 0 || (e.hp == 0 && clock_ >= e.respawn)) e.hp = e.damage * (id == IMP ? 2 : 1);
        if (strike(e, x, y, size * .55f) && e.hp == 0) e.respawn = clock_ + 3.5f + (i % 5) * .3f;
        if (e.hp == 0) {
            impact(e, false);
            continue;
        }
        r.image(GLOW, x, y + 7, 48, 0x030311);
        r.rect(x - size * .34f, y + 9, size * .68f, 5, 0x090619, 185);
        float hop = 2 * fabsf(sinf(t * 4 + i));
        if (id == WING) hop += 5 * sinf(t * 6 + i);
        float kick = SDL_max(0.f, 1 - (clock_ - e.hitTime) / .12f) * 5;
        r.image(id, x + kick * cosf(e.angle), y - hop + kick * sinf(e.angle), size);
        impact(e, false);
    }

    // Start behind the head. Each plate follows the previous one at a fixed distance.
    float bx = w * .87f + 17 * cosf(t * .9f), by = h * .46f + 20 * sinf(t * .82f);
    boss_.damage = 146;
    int maxHP = 5 * boss_.damage;
    if (boss_.hp < 0 || (boss_.hp == 0 && clock_ >= boss_.respawn)) boss_.hp = maxHP;
    strike(boss_, bx, by, 45);
    float sx = bx, sy = by;
    for (int i = 0; i < 22; i++) {
        float size = 62 - i * 1.5f;
        float bend = SDL_min(i / 7.f, 1.f);
        float angle = -circle * .25f * (1 + bend) + .42f * bend * sinf(t * 1.3f + i * .51f);
        sx += cosf(angle) * size * .50f;
        sy += sinf(angle) * size * .50f;
        strike(boss_, sx, sy, size * .4f);
        if (boss_.hp == 0 && clock_ - boss_.hitTime > i * .018f) continue;
        r.image(GLOW, sx, sy + 7, size * 1.7f, 0x060211);
        r.image(RIB, sx, sy, size, 0xffffff, 255, angle + circle * .5f);
        r.image(GLOW, sx, sy, size * .78f, 0xc22aff, 132);
    }
    if (boss_.hp == 0 && boss_.lastShot == volley_ && boss_.respawn <= clock_)
        boss_.respawn = clock_ + 9;

    if (boss_.hp > 0) {
        r.image(GLOW, bx, by, 172, 0x9614ef, 181);
        r.image(WYRM, bx, by, 98);
        r.image(GLOW, bx - 13, by - 2, 30, 0xff2391, 224);
        if (boss_.hp < maxHP) {
            r.rect(bx - 24, by - 50, 48, 3, 0x211429);
            r.rect(bx - 24, by - 50, 48.f * boss_.hp / maxHP, 3, 0xff5476);
        }
        // The wyrm's projectile fan.
        float base = atan2f(py - by, px - bx);
        for (int i = -5; i <= 5; i++) {
            float a = base + i * .18f;
            float distance = 41 + fmodf(t * 84 + 64, 204);
            float x = bx + cosf(a) * distance, y = by + sinf(a) * distance;
            r.line(x, y, x - 19 * cosf(a), y - 19 * sinf(a), 2, 0xf813ae, 170);
            r.image(GLOW, x, y, 42, 0xff11a2);
            r.image(WHITE, x, y, 7, 0xff39bf, 255, .785f);
            r.rect(x - 2, y - 2, 4, 4, 0xffecfc);
        }
    }
    lastReach_ = reach;

    impact(boss_, true);

    // Floating loot and sparks.
    for (int i = 0; i < (effects_ == 0 ? 24 : effects_ == 1 ? 85 : 160); i++) {
        float x = randomInt(seed, int(w)), y = randomInt(seed, int(h));
        float f = .5f + .5f * sinf(t * 3 + i);
        unsigned c = i % 3 ? 0x3fdfff : 0xffb83e;
        r.image(GLOW, x, y, 20, c, 125);
        r.image(WHITE, x, y, 2 + f * 3, c, 255, .785f);
        if (f > .8f) r.image(SPARK, x, y, 10, 0xfffad9);
    }

    // Rotating ice shards, with gaps for the hero and the crosshair.
    r.image(GLOW, px, py, 270, 0x1755cf, 125);
    for (int i = 0; i < (effects_ == 0 ? 0 : 24); i++) {
        float a = i * circle / 24 + t * .23f;
        float d = 81 + 7 * sinf(t * 2 + 3 * i);
        float x = px + d * cosf(a), y = py + d * sinf(a);
        float size = i % 2 ? 16 : 32;
        r.image(GLOW, x, y, 63, 0x0b91ff, 190);
        r.image(SHARD, x, y, size, 0x77caff, 255, a + 1.82f);
        for (int j = 0; j < (effects_ == 1 ? 3 : 8); j++) {
            float length = d + randomInt(seed, 32) - 16;
            float b = a - randomInt(seed, 20) * .01f;
            r.rect(px + cosf(b) * length, py + sinf(b) * length, 2, 2, 0x90ddff, 202);
        }
    }
    for (int i = 0; i < 4; i++) {
        float a = i * circle / 4 - t * .92f;
        float x = px + 48 * cosf(a), y = py + 48 * sinf(a);
        r.image(GLOW, x, y, 52, 0x24ddff, 135);
        r.image(SWORD, x, y, 27, 0xffffff, 255, a + .8f);
    }

    if (shot_ > 0) {
        if (shot_ > .30f) {
            r.image(GLOW, originX_ + cosf(direction_) * 24, originY_ + sinf(direction_) * 24, 72,
                    0xff8a27, 170);
            r.image(SPARK, originX_ + cosf(direction_) * 24, originY_ + sinf(direction_) * 24, 28,
                    0xffef9e);
        }

        for (int i = -1; i <= 1; i++) {
            float a = direction_ + .095f * i;
            float x = originX_ + cosf(a) * reach, y = originY_ + sinf(a) * reach;
            float tail = SDL_min(90.f, reach);
            float tx = x - cosf(a) * tail, ty = y - sinf(a) * tail;
            r.line(tx, ty, x, y, 9, 0xff621d, 100);
            r.line(tx, ty, x, y, 4, 0xffae31);
            r.line(tx, ty, x, y, 2, 0xfffad2);
            r.image(SPARK, x, y, 32, 0xffeb88);
        }
    }

    r.image(GLOW, px, py, 72, 0x070519, 234);
    drawCharacter(px, py, 1.45f, character_);
    r.image(SWORD, px + cosf(aim_) * 21, py + sinf(aim_) * 21, 27, 0xffffff, 255,
            aim_ + circle / 4);
    if (mouseX_ > menuX() + 212 * uiScale() && screen_ == HOME) {
        for (int i = 0; i < 4; i++) {
            float a = i * circle / 4;
            r.line(mouseX_ + 6 * cosf(a), mouseY_ + 6 * sinf(a), mouseX_ + 10 * cosf(a),
                   mouseY_ + 10 * sinf(a), 1, 0xffce86);
        }
    }
}
