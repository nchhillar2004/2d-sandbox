#include "Game.hpp"
#include <math.h>

// Keep each row in the same order as Part in Game.hpp.
static const int choices[] = {2, 4, 4, 5, 5, 3, 4, 3};
static const char *names[][5] = {{"Male", "Female"},
                                 {"Warden", "Ranger", "Ember", "Mystic"},
                                 {"Crop", "Shaggy", "Long", "Shaved"},
                                 {"Raven", "Copper", "Silver", "Honey", "Plum"},
                                 {"Ice", "Jade", "Amber", "Violet", "Brown"},
                                 {"None", "Short", "Full"},
                                 {"None", "Crown", "Mage", "Horns"},
                                 {"None", "Round", "Shades"}};

const char *Game::optionName(int row)
{
    return names[row][draft_.option[row]];
}

bool Game::adjustable(int row)
{
    return (screen_ == SETTINGS && row >= 2 && row <= 4) || (screen_ == EDITOR && row < PARTS) ||
           (screen_ == CREATE_WORLD && (row == 2 || row == 3));
}

void Game::choose(int step)
{
    error_ = "";
    if (screen_ == SETTINGS) {
        if (selected_ == 2) cap_ = (cap_ + 6 + step) % 6;
        if (selected_ == 3) scaleIndex_ = (scaleIndex_ + 4 + step) % 4;
        if (selected_ == 4) effects_ = (effects_ + 3 + step) % 3;
        saveSettings();
        return;
    }
    if (screen_ == EDITOR && selected_ < PARTS) {
        int count = choices[selected_];
        int &value = draft_.option[selected_];
        value = (value + count + step) % count;
    }
    if (screen_ == CREATE_WORLD && selected_ == 2) current_.size = (current_.size + 3 + step) % 3;
    if (screen_ == CREATE_WORLD && selected_ == 3)
        current_.start((current_.difficulty + 5 + step) % 5);
}

void Game::loadCharacter()
{
    char *path = nullptr;
    if (SDL_asprintf(&path, "%scharacter.txt", folder_) < 0) return;
    size_t length = 0;
    char *data = (char *)SDL_LoadFile(path, &length);
    SDL_free(path);
    if (!data) return;
    Look look;
    bool valid = length == PARTS;
    for (int i = 0; i < PARTS && valid; i++) {
        look.option[i] = data[i] - '0';
        valid = look.option[i] >= 0 && look.option[i] < choices[i];
    }
    SDL_free(data);
    if (valid) {
        character_ = look;
        customized_ = true;
    }
}

bool Game::saveCharacter()
{
    char *path = nullptr;
    if (!folder_ || SDL_asprintf(&path, "%scharacter.txt", folder_) < 0) return false;
    char data[PARTS];
    for (int i = 0; i < PARTS; i++)
        data[i] = char('0' + draft_.option[i]);
    bool ok = SDL_SaveFile(path, data, PARTS);
    SDL_free(path);
    if (ok) {
        character_ = draft_;
        customized_ = true;
    }
    return ok;
}

// Draw one layer on the same 24 by 28 grid for both the editor and the menu knight.
static void block(Renderer &r, float x, float y, float p, int left, int top, int w, int h,
                  unsigned c)
{
    r.rect(x + (left - 12) * p, y + (top - 14) * p, w * p, h * p, c);
}

void Game::drawCharacter(float x, float y, float p, const Look &look)
{
    const int *a = look.option;
    const unsigned hair[] = {0x39304c, 0xbb5432, 0xc4c9dd, 0xe9a84f, 0x8f4d99};
    const unsigned eyes[] = {0x3aceff, 0x22b78c, 0xffb51f, 0xab77ff, 0x945035};
    const unsigned cloth[] = {0x5971aa, 0x238c73, 0xc63d42, 0x8652cb};
    const unsigned trim[] = {0xbadfff, 0xb0f5bc, 0xffb04c, 0xf4a4ff};
    unsigned ink = 0x110e22, skin = 0xffc38d, shade = 0xc67454, brass = 0xffc269;
    unsigned color = cloth[a[OUTFIT]], light = trim[a[OUTFIT]], locks = hair[a[HAIR]];
    int narrow = a[BODY];

    // Boots, cape, shoulders, belt and breastplate.
    block(draw_, x, y, p, 5, 16, 14, 10, ink);
    block(draw_, x, y, p, 6, 18, 12, 7, 0x822c44);
    for (int side = 0; side < 2; side++) {
        int foot = 6 + side * 7;
        block(draw_, x, y, p, foot, 22, 5, 6, ink);
        block(draw_, x, y, p, foot + 1, 24, 3, 3, 0x70404a);
        block(draw_, x, y, p, foot + 1, 24, 3, 1, brass);
        int arm = 2 + narrow + side * (15 - 2 * narrow);
        block(draw_, x, y, p, arm, 15, 5, 8, ink);
        block(draw_, x, y, p, arm + 1, 16, 3, 4, color);
        block(draw_, x, y, p, arm + 1, 16, 3, 1, light);
        block(draw_, x, y, p, arm + 1, 21, 3, 1, shade);
    }
    block(draw_, x, y, p, 7 + narrow, 15, 10 - 2 * narrow, 9, color);
    block(draw_, x, y, p, 8, 16, 8, 2, light);
    block(draw_, x, y, p, 7, 21, 10, 2, ink);
    block(draw_, x, y, p, 11, 21, 2, 2, brass);
    block(draw_, x, y, p, 11, 17, 2, 2, light);
    if (a[OUTFIT] == 1)
        for (int i = 0; i < 5; i++)
            block(draw_, x, y, p, 8 + i, 20 - i, 2, 1, 0x743e39);
    if (a[OUTFIT] == 3) block(draw_, x, y, p, 7, 23, 10, 2, 0x522f85);

    // Head, hair and face.
    block(draw_, x, y, p, 4, 5, 16, 9, ink);
    block(draw_, x, y, p, 6, 3, 12, 13, ink);
    block(draw_, x, y, p, 5, 6, 14, 7, shade);
    block(draw_, x, y, p, 7, 4, 10, 11, skin);
    if (a[HAIR] != 3) {
        block(draw_, x, y, p, 5, 5, 14, 3, locks);
        block(draw_, x, y, p, 7, 3, 10, 3, locks);
        block(draw_, x, y, p, 8, 4, 6, 1, 0xffe0ac);
        block(draw_, x, y, p, 5, 7, 2, 3, locks);
        block(draw_, x, y, p, 17, 7, 2, 3, locks);
    }
    if (a[HAIR] == 1) {
        block(draw_, x, y, p, 4, 4, 5, 3, locks);
        block(draw_, x, y, p, 8, 2, 4, 3, locks);
        block(draw_, x, y, p, 8, 7, 3, 2, locks);
        block(draw_, x, y, p, 15, 3, 3, 3, locks);
    }
    if (a[HAIR] == 2) {
        block(draw_, x, y, p, 4, 7, 3, 11, locks);
        block(draw_, x, y, p, 17, 7, 3, 11, locks);
    }
    for (int eye = 8; eye <= 14; eye += 6) {
        block(draw_, x, y, p, eye, 9, 2, 3, ink);
        block(draw_, x, y, p, eye, 10, 2, 1, eyes[a[EYES]]);
        if (narrow) block(draw_, x, y, p, eye - 1, 9, 4, 1, ink);
    }
    block(draw_, x, y, p, 11, 13, 2, 1, shade);
    if (a[BEARD]) {
        block(draw_, x, y, p, 7, 12, 2, 3, locks);
        block(draw_, x, y, p, 15, 12, 2, 3, locks);
        block(draw_, x, y, p, 8, 14, 8, 2, locks);
        if (a[BEARD] == 2) block(draw_, x, y, p, 9, 15, 6, 3, locks);
    }
    if (a[HAT] == 1) {
        block(draw_, x, y, p, 5, 4, 14, 2, brass);
        for (int i = 5; i <= 17; i += 6)
            block(draw_, x, y, p, i, 1, 2, 4, brass);
        block(draw_, x, y, p, 11, 4, 2, 2, 0xe13054);
    }
    if (a[HAT] == 2) {
        for (int i = 0; i < 5; i++)
            block(draw_, x, y, p, 11 - i, i, 4 + 2 * i, 1, 0x9051bf);
        block(draw_, x, y, p, 3, 5, 18, 2, 0x59377b);
        block(draw_, x, y, p, 7, 4, 10, 1, brass);
    }
    if (a[HAT] == 3) {
        block(draw_, x, y, p, 5, 4, 14, 3, 0x676181);
        block(draw_, x, y, p, 11, 3, 2, 5, 0xcad0ef);
        for (int i = 0; i < 4; i++) {
            block(draw_, x, y, p, 2 + i, 1 + i, 2, 2, 0xffefca);
            block(draw_, x, y, p, 20 - i, 1 + i, 2, 2, 0xffefca);
        }
    }
    if (a[GLASSES]) {
        block(draw_, x, y, p, 11, 10, 2, 1, ink);
        for (int i = 6; i <= 13; i += 7) {
            if (a[GLASSES] == 2) {
                block(draw_, x, y, p, i, 9, 5, 3, ink);
                block(draw_, x, y, p, i + 1, 9, 2, 1, 0x8cbada);
            } else {
                block(draw_, x, y, p, i, 9, 1, 3, 0x70432d);
                block(draw_, x, y, p, i + 4, 9, 1, 3, 0x70432d);
                block(draw_, x, y, p, i + 1, 8, 3, 1, 0x70432d);
                block(draw_, x, y, p, i + 1, 12, 3, 1, 0x70432d);
            }
        }
    }
}

void Game::drawPortrait()
{
    float x = 350, y = 0;
    draw_.image(GLOW, x, y, 380, 0x6734a2, 175);
    draw_.image(GLOW, x, y + 96, 220, 0x5ae1ff, 80);
    for (int i = 0; i < 48; i++) {
        float a = i * 6.283185f / 48 + motion_ * .12f;
        draw_.image(WHITE, x + cosf(a) * 112, y + sinf(a) * 112, i % 6 ? 2 : 6, 0xe1ac71, 140, a);
    }
    draw_.rect(x - 74, y + 83, 148, 6, 0x756186);
    draw_.rect(x - 88, y + 89, 176, 8, 0x352e54);
    draw_.rect(x - 98, y + 97, 196, 4, 0x1e1839);
    drawCharacter(x, y - 2 + roundf(sinf(motion_ * 3) * 2), 6, draft_);
    draw_.center(x, y + 135, "Cosmetic only", 11, 0xdac6f0);
}
