#include "Game.hpp"
#include <math.h>

// Save order never changes. The inventory uses its own display order below.
static const int choices[] = {2, 6, 6, 10, 8, 3, 5, 4, 8, 7};
static const char *labels[] = {"Body",  "Outfit", "Hair style", "Hair color", "Eyes",
                               "Beard", "Hat",    "Glasses",    "Skin",       "Scarf"};
static const char *names[][10] = {
    {"Male", "Female"},
    {"Warden", "Ranger", "Ember", "Mystic", "Ash", "Ivory"},
    {"Crop", "Shaggy", "Long", "Shaved", "Windswept", "High ponytail"},
    {"Raven", "Copper", "Silver", "Honey", "Plum", "Chestnut", "Jade", "Rose", "Ocean", "Crimson"},
    {"Ice", "Jade", "Amber", "Violet", "Brown", "Ruby", "Frost", "Onyx"},
    {"None", "Short", "Full"},
    {"None", "Crown", "Mage", "Horns", "Headband"},
    {"None", "Round", "Shades", "Monocle"},
    {"Porcelain", "Peach", "Sand", "Bronze", "Umber", "Ebony", "Moss", "Lilac"},
    {"Crimson", "Amber", "Azure", "Mint", "Violet", "Pearl", "Onyx"}};

void Game::loadCharacter()
{
    char *path = nullptr;
    if (SDL_asprintf(&path, "%scharacter.txt", folder_) < 0) return;
    size_t length = 0;
    char *data = (char *)SDL_LoadFile(path, &length);
    SDL_free(path);
    if (!data) return;
    Look look;
    bool valid = length == 8 || length == PARTS;
    for (int i = 0; valid && i < int(length); i++) {
        int n = data[i] - '0';
        valid = n >= 0 && n < choices[i];
        if (valid) look.option[i] = n;
    }
    SDL_free(data);
    if (valid) character_ = look;
}

bool Game::saveCharacter()
{
    char *path = nullptr;
    if (!folder_ || SDL_asprintf(&path, "%scharacter.txt", folder_) < 0) return false;
    char data[PARTS];
    for (int i = 0; i < PARTS; i++)
        data[i] = char('0' + draft_.option[i]);
    bool saved = SDL_SaveFile(path, data, PARTS);
    SDL_free(path);
    if (saved) character_ = draft_;
    return saved;
}

// Shared geometry for drawing and mouse input.
static constexpr int gridX = 316, gridY = -132, stepX = 25, stepY = 27;
static constexpr int actionX = 231, actionY = 148;
static const int order[] = {0, 8, 2, 3, 4, 1, 9, 5, 6, 7};

void Game::applyChoice()
{
    play(selected_ == PARTS ? (column_ == 0 ? ACCEPT : BACK) : CLICK);
    error_ = "";
    if (selected_ == PARTS) {
        if (column_ == 0) {
            if (saveCharacter())
                change(HOME);
            else
                error_ = "Could not save character";
        } else if (column_ == 1) {
            draft_ = Look{};
        } else
            change(HOME);
        return;
    }
    int part = order[selected_];
    // Swap the two default hairstyles only when the old default is still in use.
    if (part == BODY && draft_.option[HAIR] == 4 + draft_.option[BODY])
        draft_.option[HAIR] = 4 + column_;
    draft_.option[part] = column_;
}

void Game::editorPointer(float x, float y, bool click)
{
    if (y >= actionY && y < actionY + 25 && x >= actionX && x < actionX + 339) {
        if (fmodf(x - actionX, 113) >= 107) return;
        selected_ = PARTS;
        column_ = int((x - actionX) / 113);
    } else {
        if (x < gridX || y < gridY || y >= gridY + PARTS * stepY) return;
        int row = int((y - gridY) / stepY);
        int width = order[row] == BODY ? 75 : stepX;
        int col = int((x - gridX) / width);
        if (col >= choices[order[row]] || fmodf(x - gridX, width) >= width - 3 ||
            fmodf(y - gridY, stepY) >= 22)
            return;
        selected_ = row;
        column_ = col;
    }
    if (click) applyChoice();
}

void Game::editorKey(SDL_Keycode key)
{
    if (key == SDLK_ESCAPE) {
        change(HOME);
        return;
    }
    if (key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE) {
        applyChoice();
        return;
    }
    if (key == SDLK_UP || key == SDLK_DOWN || key == SDLK_TAB) {
        selected_ = (selected_ + (key == SDLK_UP ? PARTS : 1)) % (PARTS + 1);
        column_ = selected_ == PARTS ? 0 : draft_.option[order[selected_]];
    }
    int count = selected_ == PARTS ? 3 : choices[order[selected_]];
    if (key == SDLK_LEFT) column_ = (column_ + count - 1) % count;
    if (key == SDLK_RIGHT) column_ = (column_ + 1) % count;
}

void Game::drawEditor()
{
    Renderer &r = draw_;
    const unsigned gold = 0xffca79, pale = 0xffefd7, muted = 0xb6b0cc;
    r.text(0, -159, "Edit character", 17, pale);
    r.rect(0, -143, 564, 1, 0x504262);
    r.rect(212, -129, 1, 258, 0x392e50);
    r.image(GLOW, 99, -4, 270, 0x6948b8, 170);
    for (int i = 0; i < 23; i++) {
        float x = 9 + (i * 59) % 180, y = 91 - fmodf(i * 73 + clock_ * 11, 196);
        r.image(SPARK, x, y, i % 4 ? 3 : 6, gold, int(72 + 62 * sinf(i + clock_ * 2)));
    }
    r.rect(26, 87, 143, 6, 0x463457);
    r.rect(36, 85, 124, 3, 0x967586);
    r.rect(18, 93, 159, 4, 0x271e3e);
    r.rect(64, 85, 81, 3, 0x21182e);
    drawCharacter(107, 0, 5.4f, draft_);
    if (selected_ < PARTS) {
        int part = order[selected_];
        r.center(99, 118, labels[part], 9.5f, muted);
        r.center(99, 134, names[part][column_], 12, gold);
    }
    r.text(0, 160, "Esc  Cancel", 9.5f, muted);
    r.text(0, 177, error_, 10, 0xff7287);

    for (int row = 0; row < PARTS; row++) {
        int part = order[row], y = gridY + row * stepY;
        r.text(231, y + 11, labels[part], 10.5f, row == selected_ ? gold : muted);
        int pitch = part == BODY ? 75 : stepX;
        for (int n = 0; n < choices[part]; n++) {
            int x = gridX + n * pitch, w = pitch - 3;
            bool active = n == draft_.option[part];
            bool focus = selected_ == row && column_ == n;
            r.rect(x, y, w, 22, active ? gold : focus ? pale : 0x433856);
            r.rect(x + 1, y + 1, w - 2, 20, active ? 0x553534 : focus ? 0x362949 : 0x1d192e);
            unsigned dye = swatch(part, n);
            if (dye) {
                r.rect(x + 4, y + 4, 14, 14, dye);
                r.rect(x + 4, y + 4, 14, 2, 0xffffff, 46);
                r.rect(x + 4, y + 16, 14, 2, 0x140e24, 58);
            } else if (part == BODY) {
                r.center(x + w / 2, y + 11, names[part][n], 10, active ? gold : pale);
            } else if (n == 0 && (part == BEARD || part == HAT || part == GLASSES)) {
                r.line(x + 6, y + 16, x + 16, y + 6, 1.6f, muted);
            } else {
                Look icon = draft_;
                icon.option[HAT] = icon.option[BEARD] = icon.option[GLASSES] = 0;
                if (part != HAIR) icon.option[HAIR] = 0;
                icon.option[part] = n;
                if (part == OUTFIT)
                    drawLook(x + 11, y + 7, 1, icon, part);
                else if (part == HAIR && n >= 4)
                    drawLook(x + 13, y + 18, .84f, icon, part);
                else
                    drawLook(x + 12, y + 19, 1, icon, part);
            }
            if (active) r.image(WHITE, x + w - 2, y + 20, 4, gold, 255, .7854f);
        }
    }
    const char *actions[] = {"Save changes", "Reset", "Back"};
    for (int n = 0; n < 3; n++) {
        bool focus = selected_ == PARTS && column_ == n;
        int x = actionX + 113 * n;
        r.rect(x, actionY, 107, 25, focus ? pale : n == 0 ? gold : 0x534168);
        r.rect(x + 1, actionY + 1, 105, 23, focus ? 0x68422d : n == 0 ? 0x402637 : 0x1b172e);
        r.center(x + 53, actionY + 12, actions[n], 10.5f, n == 0 ? gold : pale);
    }
}
