#include "Game.hpp"
#include <math.h>

static constexpr unsigned gold = 0xffce86;
static constexpr unsigned pale = 0xffefcf;
static constexpr unsigned gray = 0xb5adcb;

int Game::rows()
{
    switch (screen_) {
    case HOME:
        return 8;
    case CREATE_WORLD:
        return 6;
    case LOAD_WORLD:
        return 4;
    case SETTINGS:
        return 8;
    case LEAVE:
        return 2;
    default:
        return 1;
    }
}

float Game::uiScale()
{
    const float scales[] = {.85f, 1.f, 1.15f, 1.3f};
    return scales[scaleIndex_];
}
float Game::menuX()
{
    if (screen_ == EDITOR) return roundf(draw_.width / 2 - 286 * uiScale());
    if (screen_ == HOME || screen_ == LEAVE) return roundf(draw_.width * .086f);
    return roundf(draw_.width / 2 - 242 * uiScale());
}
float Game::spacing()
{
    return 28;
}
float Game::menuY()
{
    switch (screen_) {
    case HOME:
    case LEAVE:
        return -72;
    case WORLD:
    case CREDITS:
    case AWARDS:
        return 91;
    default:
        return -rows() * spacing() / 2 + 18;
    }
}

void Game::select(int row)
{
    if (row != selected_) play(CLICK);
    selected_ = row;
    error_ = "";
    if (screen_ == CREATE_WORLD && row < 2)
        SDL_StartTextInput(window_);
    else
        SDL_StopTextInput(window_);
}

void Game::change(Screen screen)
{
    SDL_ShowCursor();
    pendingDelete_ = -1;
    moving_ = false;
    screen_ = screen;
    if (screen == EDITOR) {
        draft_ = character_;
        column_ = draft_.option[BODY];
    }
    if (screen == CREATE_WORLD) {
        current_ = {};
        SDL_snprintf(seedText_, sizeof(seedText_), "%d", SDL_rand(999999) + 1);
    }
    select(0);
}

void Game::edit(const char *input)
{
    if (screen_ != CREATE_WORLD || selected_ >= 2) return;
    error_ = "";
    char *field = selected_ == 0 ? current_.name : seedText_;
    int n = int(SDL_strlen(field));
    for (int i = 0; input[i] && n < (selected_ == 0 ? 20 : 10); i++) {
        int c = (unsigned char)input[i];
        if (c >= '0' && c <= '9')
            field[n++] = char(c);
        else if (selected_ == 0 &&
                 ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || (n && c == ' ')))
            field[n++] = char(c);
    }
    field[n] = 0;
}

void Game::activate()
{
    int row = selected_;
    if (screen_ != HOME || row != 2) play(row == rows() - 1 ? BACK : ACCEPT);
    if (screen_ == HOME) {
        const Screen pages[] = {CREATE_WORLD, LOAD_WORLD, HOME,    EDITOR,
                                AWARDS,       SETTINGS,   CREDITS, LEAVE};
        if (row == 2) return;
        change(pages[row]);
    } else if (screen_ == LEAVE) {
        if (row == 0)
            change(HOME);
        else
            running_ = false;
    } else if (row == rows() - 1)
        change(HOME);
    else if (adjustable(row))
        choose(1);
    else if (screen_ == CREATE_WORLD) {
        if (row == 4 && saveWorld()) enterWorld(slot_);
    } else if (screen_ == LOAD_WORLD) {
        if (!worlds_[row].name[0]) {
            error_ = "EMPTY SLOT";
            return;
        }
        current_ = worlds_[row];
        enterWorld(row);
    } else if (screen_ == SETTINGS) {
        if (row == 0) {
            if (!SDL_GL_SetSwapInterval(vsync_ ? 0 : 1)) {
                error_ = "VSYNC UNAVAILABLE";
                return;
            }
            vsync_ = !vsync_;
        } else if (row == 1)
            showFPS_ = !showFPS_;
        else if (row == 5)
            damageText_ = !damageText_;
        saveSettings();
    }
}

// Convert the pointer back to the same local coordinates used for drawing.
int Game::hit(float x, float y)
{
    y = (y - draw_.height / 2) / uiScale();
    if (screen_ == LEAVE) {
        x = (x - draw_.width / 2) / uiScale();
        if (y >= 8 && y < 35 && fabsf(x) < 103 && fabsf(x) > 4) return x > 0;
        return -1;
    }
    x = (x - menuX()) / uiScale();
    y -= menuY();
    if (x < 0 || x >= 202 || y < 0 || y >= rows() * spacing() ||
        fmodf(y, spacing()) >= spacing() - 3)
        return -1;
    return int(y / spacing());
}

void Game::drawTitle(float x, float y)
{
    float cx = x + 100;
    for (int side = -1; side <= 1; side += 2) {
        draw_.line(cx + side * 10, y - 25, cx + side * 69, y - 25, .6f, 0xb68756);
        draw_.image(WHITE, cx + side * 71, y - 25, 2.5f, gold, 255, .785f);
    }
    draw_.image(GLOW, cx, y - 25, 48, 0xe53383, 145);
    draw_.image(WHITE, cx, y - 25, 10, gold, 255, .785f);
    draw_.image(WHITE, cx, y - 25, 8, 0x3b1633, 255, .785f);
    draw_.image(SPARK, cx, y - 25, 12, 0xff5774);
    const char *title = "RIFTWATCH";
    float left = cx - draw_.measure(title, 27) / 2 - 12;
    for (int i = 0; title[i]; i++) {
        char letter[2] = {title[i], 0};
        draw_.text(left, y + 1, letter, 27, 0x7a352d);
        draw_.text(left, y, letter, 27, pale);
        left += draw_.measure(letter, 27) + 3;
    }
}

void Game::drawMenu()
{
    float w = draw_.width, h = draw_.height;
    float y = menuY(), step = spacing();
    const char *home[] = {"Create new world", "Load world", "Join game", "Edit character",
                          "Achievements",     "Settings",   "Credits",   "Leave game"};
    const char *creation[] = {"Name", "Seed", "World size", "Difficulty", "Create world", "Back"};
    const char *settings[] = {"VSync",   "Show FPS",       "Frame limit",  "UI scale",
                              "Effects", "Damage numbers", "Sound volume", "Back"};
    const char *heading[] = {"", "New world",      "Saved worlds", "Settings", "World",
                             "", "Edit character", "Achievements", "Credits"};
    const char *effects[] = {"Low", "Medium", "High"};
    const char *scales[] = {"85%", "100%", "115%", "130%"};
    bool onHome = screen_ == HOME || screen_ == LEAVE;

    if (onHome) {
        for (int i = 0; i < 120; i++) {
            float shade = 1 - SDL_clamp((i / 120.f - .54f) * 2.2f, 0.f, 1.f);
            draw_.rect(i * w * .0045f, 0, w * .0045f, h, 0x060611, int(240 * shade));
        }
    } else
        draw_.rect(0, 0, w, h, 0x050512, 225);

    draw_.transform(uiScale(), menuX(), roundf(h / 2));
    if (screen_ == EDITOR) {
        drawEditor();
        draw_.transform(1, 0, 0);
        return;
    }
    if (onHome)
        drawTitle(0, y - 41);
    else {
        float headingY = rows() == 1 ? -115 : y - 38;
        draw_.text(0, headingY, heading[screen_], 17, pale);
        draw_.rect(0, headingY + 19, 201, .6f, 0x725366);
        if (screen_ == CREATE_WORLD) drawRules();
        if (screen_ == AWARDS) drawBadges();
        drawInfo();
    }

    int count = onHome ? 8 : rows();
    for (int i = 0; i < count; i++) {
        bool active = i == selected_ && screen_ != LEAVE;
        bool soon = onHome && i == 2;
        float top = y + i * step, middle = top + (step - 3) / 2;
        const char *label = "Back", *value = "";
        char number[16];
        if (onHome) label = home[i];
        if (screen_ == CREATE_WORLD && i < 6) {
            label = creation[i];
            if (i == 0) value = current_.name;
            if (i == 1) value = seedText_;
            if (i == 2) value = sizeName[current_.size];
            if (i == 3) value = modes[current_.difficulty].name;
        }
        if (screen_ == SETTINGS && i < 8) {
            label = settings[i];
            if (i == 0) value = vsync_ ? "On" : "Off";
            if (i == 1) value = showFPS_ ? "On" : "Off";
            if (i == 2) {
                SDL_snprintf(number, sizeof(number), "%d FPS", caps_[cap_]);
                value = cap_ ? number : "Off";
            }
            if (i == 3) value = scales[scaleIndex_];
            if (i == 4) value = effects[effects_];
            if (i == 5) value = damageText_ ? "On" : "Off";
            if (i == 6) {
                SDL_snprintf(number, sizeof(number), "%d%%", volume_ * 10);
                value = volume_ ? number : "Muted";
            }
        }
        if (screen_ == LOAD_WORLD && i < 3) label = worlds_[i].name[0] ? worlds_[i].name : "Empty";

        if (active) {
            for (int j = 0; j < 50; j++)
                draw_.rect(j * 4, top, 4, step - 3, 0xb67444, 87 - j);
            draw_.rect(0, top, 201, .55f, 0xc69562, 150);
            draw_.rect(0, top + step - 3, 201, .55f, 0xc69562, 150);
            draw_.image(GLOW, 12, middle, 32 + 4 * sinf(clock_ * 4), 0xffae38, 152);
            draw_.image(WHITE, 12, middle, 6, gold, 255, .785f);
            draw_.image(WHITE, 12, middle, 3, 0x6e3228, 255, .785f);
        } else
            draw_.image(WHITE, 12, middle, 3, 0x72647c, 255, .785f);

        float size = onHome ? 11.8f : 11;
        if (draw_.measure(label, size) > 170) size = 170 * size / draw_.measure(label, size);
        draw_.text(24, middle, label, size, soon ? 0x91899e : active ? pale : 0xd4cfe0);
        if (screen_ == LOAD_WORLD && i < 3 && worlds_[i].name[0]) {
            draw_.rect(203, top, 42, step - 3, active ? 0x522337 : 0x2b192d);
            draw_.center(224, middle, "Delete", 9.5f, 0xff9e9e);
        }
        if (soon) draw_.right(192, middle, "Coming soon", 8.7f, 0xb79bc6);
        if (screen_ == CREATE_WORLD && i < 2) {
            if (i == 0 && !*value) draw_.text(72, middle, "Auto name", 10, 0x9991b3);
            float fieldSize = 10.5f;
            float len = draw_.measure(value, fieldSize);
            if (len > 124) fieldSize *= 124 / len;
            draw_.text(67, middle, value, fieldSize, gold);
            if (active && (int(clock_ * 2) % 2 == 0))
                draw_.rect(68 + draw_.measure(value, fieldSize), middle - 5, .8f, 11, gold);
        } else if (adjustable(i)) {
            draw_.text(105, middle, "<", 11, gray);
            draw_.text(187, middle, ">", 11, gray);
            draw_.center(149, middle, value, 10.5f, gold);
        } else if (*value)
            draw_.right(188, middle, value, 10.5f, gold);
    }
    draw_.text(0, y + count * step + 10, error_, 9.5f, 0xff8793);
    draw_.transform(1, 0, 0);
    const char *hint = (screen_ == CREATE_WORLD || screen_ == SETTINGS)
                           ? "Left / Right   Adjust        Enter   Select        Esc   Back"
                           : "Enter   Select        Esc   Back";
    if (screen_ == LOAD_WORLD) hint = "Enter   Load       Del   Delete       Esc   Back";
    if (screen_ == HOME)
        hint = "WASD   Move       Click   Shoot       Enter   Select       Esc   Exit";
    draw_.text(menuX(), h - 18, hint, 9 * uiScale(), 0xb7b1c9);
    draw_.rect(w - 58, h - 26, 45, 16, 0x0b091c, 212);
    draw_.center(w - 36, h - 18, "v0.6.0", 8.5f, 0xdfd8ec);

    bool deleting = pendingDelete_ >= 0;
    if (screen_ != LEAVE && !deleting) return;
    draw_.rect(0, 0, w, h, 0x03030d, 197);
    draw_.transform(uiScale(), w / 2, h / 2);
    draw_.rect(-122, -54, 244, 108, 0x986c51);
    draw_.rect(-121, -53, 242, 106, 0x111021);
    if (deleting) {
        const char *name = worlds_[pendingDelete_].name;
        float width = draw_.measure(name, 11);
        draw_.center(0, -40, "Delete world?", 14, 0xff9696);
        draw_.center(0, -22, name, width > 220 ? 11 * 220 / width : 11, pale);
        draw_.center(0, -6, "This cannot be undone.", 9, gray);
    } else {
        draw_.center(0, -31, "Leave game?", 15, pale);
        draw_.center(0, -10, "Are you sure you want to leave?", 10.5f, gray);
    }
    int focus = deleting ? int(confirmDelete_) : selected_;
    for (int i = 0; i < 2; i++) {
        float left = -103 + 107 * i;
        draw_.rect(left, 8, 99, 27, i == focus ? 0x754334 : 0x29243a);
        draw_.center(left + 49, 21, i ? (deleting ? "Delete" : "Leave") : "Cancel", 11,
                     deleting && i ? 0xff9999
                     : i == focus  ? gold
                                   : gray);
    }
    draw_.transform(1, 0, 0);
}

void Game::drawInfo()
{
    char line[96];
    if (screen_ == LOAD_WORLD && selected_ < 3) {
        World &slot = worlds_[selected_];
        if (!slot.name[0]) return;
        float width = draw_.measure(slot.name, 13);
        draw_.text(266, -42, slot.name, width > 225 ? 13 * 225 / width : 13, pale);
        draw_.text(266, -16, modes[slot.difficulty].name, 12, gold);
        SDL_snprintf(line, sizeof(line), "%s   /   %d x %d", sizeName[slot.size],
                     worldTiles[slot.size], worldTiles[slot.size]);
        draw_.text(266, 10, line, 10, gray);
        SDL_snprintf(line, sizeof(line), "Seed   %d", slot.seed);
        draw_.text(266, 30, line, 10, gray);
    }
    if (screen_ == CREDITS) {
        draw_.text(0, -55, "Riftwatch", 16, gold);
        draw_.text(0, -22, "C++20   /   SDL3   /   OpenGL", 11, pale);
        draw_.text(0, 4, "Lettering   /   Rift Pixel", 11, gray);
        draw_.text(0, 30, "OpenGL loader   /   GLAD", 11, gray);
        draw_.image(GLOW, 345, 0, 300, 0x63379a, 145);
        draw_.image(KNIGHT, 345, 0, 114);
    }
    if (screen_ == SETTINGS) {
        const char *titles[] = {"Vertical sync",  "Frame rate",     "Frame limit",
                                "Interface size", "Battle effects", "Damage numbers",
                                "Sound volume",   "Back to menu"};
        const char *first[] = {"Sync frames to the display.",
                               "Show the current FPS in the corner.",
                               "Limit how many frames the game draws.",
                               "Resize menu text and controls.",
                               "Change the amount of visible particles.",

                               "Show damage when a shot connects.",
                               device_ ? "Adjust menu and combat sounds."
                                       : "Audio device unavailable.",
                               "Changes save automatically."};
        const char *second[] = {"This can prevent screen tearing.",
                                "",
                                "VSync can set a lower limit.",
                                "The battlefield stays the same size.",
                                "Hits still deal the same damage.",
                                "",

                                "",
                                ""};
        draw_.text(258, -30, titles[selected_], 14, gold);
        draw_.text(258, 0, first[selected_], 10.5f, pale);
        draw_.text(258, 20, second[selected_], 10.5f, gray);
    }
}

void Game::drawBadges()
{
    const char *title[] = {"First light", "Far horizons", "No return"};
    const char *task[] = {"Create a world", "Create a large world", "Create a Hellbound world"};
    for (int i = 0; i < 3; i++) {
        bool won = badges_ & (1 << i);
        float y = -65 + 42 * i;
        draw_.image(WHITE, 11, y + 7, 16, won ? gold : 0x514963, 255, .785f);
        draw_.image(WHITE, 11, y + 7, 13, 0x141226, 255, .785f);
        draw_.image(SPARK, 11, y + 7, 14, won ? gold : 0x514963);
        draw_.text(32, y, title[i], 11, won ? gold : pale);
        draw_.text(32, y + 15, task[i], 9.5f, gray);
        draw_.right(262, y + 7, won ? "Earned" : "Locked", 10, won ? gold : gray);
    }
    draw_.text(0, 69, "Peaceful worlds do not count.", 9.5f, gray);
}

void Game::drawRules()
{
    float x = 249, y = -110;
    int mode = current_.difficulty, size = current_.size;
    const Rules &rules = modes[mode];
    const unsigned tint[] = {0x78e3d0, 0x89d88b, gold, 0xff9063, 0xff608c};
    unsigned accent = tint[mode];
    char line[100];
    draw_.rect(x - 14, y - 11, 280, 244, 0x100f21, 234);
    draw_.rect(x - 14, y - 11, 280, 1, accent);
    draw_.text(x, y + 6, rules.name, 16, accent);
    const int icon[] = {SPARK, SHARD, KNIGHT, IMP, WYRM};
    draw_.image(GLOW, x + 228, y + 14, 74, accent, 88);
    draw_.image(icon[mode], x + 228, y + 14, 36);
    SDL_snprintf(line, sizeof(line), "%s   /   %d x %d tiles", sizeName[size], worldTiles[size],
                 worldTiles[size]);
    draw_.text(x, y + 27, line, 9.5f, gray);
    draw_.rect(x, y + 43, 250, .6f, 0x504057);

    const char *stats[] = {"Player HP and damage", "Enemy HP and damage", "XP per kill"};
    float multiplier[] = {rules.hero, rules.enemy, rules.killXP};
    for (int i = 0; i < 3; i++) {
        draw_.text(x, y + 60 + 21 * i, stats[i], 10.5f, gray);
        int percent = int(roundf((multiplier[i] - 1) * 100));
        const char *value = "Unchanged";
        if (percent != 0) {
            SDL_snprintf(line, sizeof(line), "%s by %d%%", percent > 0 ? "Increased" : "Decreased",
                         SDL_abs(percent));
            value = line;
        }
        if (mode == PEACEFUL && i == 0) value = "Immortal";
        if (mode == PEACEFUL && i == 1) value = "Passive";
        draw_.right(x + 250, y + 60 + 21 * i, value, 10.5f, percent ? accent : pale);
    }

    draw_.rect(x, y + 118, 250, .6f, 0x504057);
    const char *detail[][4] = {
        {"No hostile attacks", "You cannot die.", "Achievements are disabled.", ""},
        {"Unlimited lives", "Safe respawn. Keep all loot.", "10% more enemy loot and resources.",
         ""},
        {"8 lives", "Safe respawn. Lose 50% of loot.", "Explore or beat bosses to gain lives.",
         "You can hold up to 8 lives."},
        {"3 lives", "Safe respawn. Lose 80% of loot.", "Enemies drop 10% less loot.",
         "Only bosses restore lives, up to 3."},
        {"One attempt", "Death ends the run.", "No extra lives or respawns.", ""}};
    for (int i = 0; i < 4; i++)
        draw_.text(x, y + 135 + i * 19, detail[mode][i], 10.5f, i == 0 ? accent : pale);
    for (int i = 0; i < 5; i++)
        draw_.rect(x + i * 51, y + 217, 47, 2, i <= mode ? accent : 0x443955);
}
bool Game::adjustable(int row)
{
    return (screen_ == SETTINGS && ((row >= 2 && row <= 4) || row == 6)) ||
           (screen_ == CREATE_WORLD && (row == 2 || row == 3));
}

void Game::choose(int step)
{
    if (screen_ != SETTINGS) play(CLICK);
    error_ = "";
    if (screen_ == SETTINGS) {
        if (selected_ == 6) {
            volume_ = (volume_ + 11 + step) % 11;
            for (Clip &clip : sounds_)
                if (clip.stream) SDL_SetAudioStreamGain(clip.stream, volume_ * .1f);
        }
        if (selected_ == 2) cap_ = (cap_ + 6 + step) % 6;
        if (selected_ == 3) scaleIndex_ = (scaleIndex_ + 4 + step) % 4;
        play(CLICK);
        if (selected_ == 4) effects_ = (effects_ + 3 + step) % 3;
        saveSettings();
        return;
    }
    if (screen_ == CREATE_WORLD && selected_ == 2) current_.size = (current_.size + 3 + step) % 3;
    if (screen_ == CREATE_WORLD && selected_ == 3)
        current_.start((current_.difficulty + 5 + step) % 5);
}
