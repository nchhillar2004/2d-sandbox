#include "Game.hpp"
#include <math.h>

static const unsigned amber = 0xffcd7a, cream = 0xffefcd, ice = 0x84e9f2, dim = 0xbfb7ce;
static void panel(Renderer &r, float x, float y, float w, float h)
{
    r.rect(x - 1, y - 1, w + 2, h + 2, 0x13121c, 244);
    r.rect(x, y, w, h, 0x131426, 229);
    r.rect(x, y, w, 1, 0xab7e58, 220);
}

void Game::drawHud()
{
    Renderer &r = draw_;
    float w = r.width, h = r.height, c = w / 2, v = h / 2;
    Point p = run_.player;
    char s[144];
    if (paused_ || run_.health <= 0) {
        r.rect(0, 0, w, h, 0x0a0917, 192);
        panel(r, c - 190, v - 152, 380, 304);
        r.center(c, v - 124, run_.health ? "Expedition paused" : "Your expedition has ended", 16,
                 amber);
        const char *key[] = {
            "WASD",        "Left click", "E / Right click", "1 / 2", "3 / 4 / 5 / 6",
            "Right click", "F",          "Q / H",           "M",     "Esc"};
        const char *actions[] = {"Move and explore",
                                 "Attack or place selected item",
                                 "Interact or gather",
                                 "Sword / Bow",
                                 "Wall / Gate / Planks / Tower",
                                 "Dismantle a structure",
                                 "Rally squad or guard safe point",
                                 "Use tonic / Return to safety",
                                 "Regional map",
                                 "Resume"};
        if (run_.health) {
            for (int i = 0; i < 10; i++) {
                r.text(c - 164, v - 92 + 19 * i, key[i], 10, amber);
                r.text(c - 49, v - 92 + 19 * i, actions[i], 10, cream);
            }
        } else
            r.center(c, v, "No lives remain.", 11, dim);
        r.center(c, v + 111, "Enter    Save and return to menu", 11, ice);
        r.center(c, v + 134,
                 saveFailed_ ? "Save failed. Check disk space and retry."
                             : "Autosave every 20 seconds",
                 9, saveFailed_ ? 0xff7373 : dim);
        return;
    }
    if (mapOpen_) {
        drawMap();
        return;
    }

    panel(r, 12, 12, 176, 51);
    r.image(WHITE, 26, 27, 9, 0xf45456, 255, .785f);
    r.rect(39, 23, 135, 8, 0x432739);
    r.rect(39, 23, 135 * run_.health / (100 * modes[current_.difficulty].hero), 8, 0xcd3454);
    r.rect(39, 23, 135 * run_.health / (100 * modes[current_.difficulty].hero), 2, 0xff7672);
    SDL_snprintf(s, sizeof(s), "HP %d    %s", run_.health, modes[current_.difficulty].name);
    r.text(20, 47, s, 9.5f, cream);
    if (current_.lives > 0) {
        SDL_snprintf(s, sizeof(s), current_.lives == 1 ? "%d life" : "%d lives", current_.lives);
        r.right(178, 47, s, 9, amber);
    }

    panel(r, w - 241, 12, 229, 51);
    const int icons[] = {LOGS, CRAG, BOTTLE, COFFER};
    int counts[] = {run_.wood, run_.stone, run_.tonics, run_.coins};
    for (int i = 0; i < 4; i++) {
        r.image(icons[i], w - 225 + 56 * i, 31, 21);
        SDL_snprintf(s, sizeof(s), "%d", counts[i]);
        r.text(w - 213 + 56 * i, 28, s, counts[i] > 999 ? 7 : 10, cream);
    }
    SDL_snprintf(s, sizeof(s), "%d soldiers   /   %s", run_.guards,
                 run_.rally ? "Following" : "On guard");
    r.text(w - 229, 49, s, 9.5f, ice);
    r.right(w - 20, 49, "F", 10, amber);
    const char *place = land_.place(int(p.x), int(p.y));
    float width = r.measure(place, 12) + 38;
    panel(r, c - width / 2, 12, width, 26);
    r.center(c, 25, place, 12, cream);
    if (noteTime_ > 0 || saveFailed_) {
        const char *message = saveFailed_ ? "Save failed. Esc to retry" : note_;
        float length = r.measure(message, 10) + 20;
        panel(r, c - length / 2, 46, length, 20);
        r.center(c, 56, message, 10, saveFailed_ ? 0xff8383 : amber);
    }

    Point m = pointer();
    int tx = int(floorf(m.x)), ty = int(floorf(m.y));
    float mx = c + (tx + .5f - p.x) * unit, my = v + (ty + .5f - p.y) * unit;
    if (tool_ >= 2) {
        unsigned col = hypotf(tx + .5f - p.x, ty + .5f - p.y) <= 3.25f ? 0x87f8ad : 0xff576e;
        r.rect(mx - 13, my - 13, 26, 26, col, 65);
        for (int i = -1; i <= 1; i += 2) {
            r.rect(mx - 13, my + i * 12, 26, 1, col);
            r.rect(mx + i * 12, my - 13, 1, 26, col);
        }
    }
    int x, y;
    nearest(x, y);
    if (x >= 0) {
        const char *labels[] = {
            "",     "Chop tree",        "Mine stone", "Salvage",        "",     "",
            "",     "Open chest",       "",           "Set safe point", "Rest", "",
            "Heal", "Recruit  15 gold", "Rescue",     "Set safe point"};
        int o = land_.at(x, y).object;
        SDL_snprintf(s, sizeof(s), "E   %s", labels[o]);
        float length = r.measure(s, 9) + 14;
        float u = c + (x + .5f - p.x) * unit, a = v + (y + .5f - p.y) * unit - 47;
        panel(r, u - length / 2, a - 8, length, 16);
        r.center(u, a, s, 9, amber);
    }
    const int tools[] = {SWORD, BOW, BRICK, ARCH, LOGS, SENTRY};
    const char *descriptions[] = {"Sword",
                                  "Bow",
                                  "Wall   3 stone   /   Repair   1 stone",
                                  "Gate   3 wood",
                                  "Planks   1 wood",
                                  "Guard tower   5 wood + 6 stone"};
    for (int i = 0; i < 6; i++) {
        float u = c - 117 + 39 * i;
        r.rect(u, h - 44, 36, 36, i == tool_ ? amber : 0x5e5260);
        r.rect(u + 1, h - 43, 34, 34, i == tool_ ? 0x472637 : 0x121222);
        r.image(tools[i], u + 20, h - 24, 24, (i == 1 && !run_.weapon) ? 0x54516a : 0xffffff, 255,
                i == 0 ? .7f : 0);
        SDL_snprintf(s, sizeof(s), "%d", i + 1);
        r.text(u + 4, h - 36, s, 8, cream);
    }
    const char *tool = descriptions[tool_];
    if (tool_ == 1)
        tool = run_.weapon == 2 ? "Storm bow" : run_.weapon ? "Bow" : "Bow   /   Search a chest";
    float length = r.measure(tool, 9) + 13;
    panel(r, c - length / 2, h - 66, length, 17);
    r.center(c, h - 57, tool, 9, amber);
    panel(r, 12, h - 34, 168, 23);
    r.text(21, h - 22, "M   Map     Esc   Controls", 9.5f, cream);
    panel(r, w - 185, h - 34, 173, 23);
    r.center(w - 98, h - 22, "H   Return    Q   Tonic", 9.5f, cream);
}

void Game::drawMap()
{
    Renderer &r = draw_;
    r.rect(0, 0, r.width, r.height, 0x070719, 210);
    float cx = r.width / 2, cy = r.height / 2;
    int x0 = int(run_.player.x) - 96, y0 = int(run_.player.y) - 96;
    panel(r, cx - 297, cy - 213, 594, 426);
    float left = cx - 278, top = cy - 191;
    const unsigned g[] = {0x345946, 0x213934, 0x523e58, 0xa48c58,
                          0x184669, 0xac8755, 0x9b8395, 0xc08558};
    for (int j = 0; j < 192; j++) {
        int start = 0;
        unsigned last = 0;
        for (int i = 0; i <= 192; i++) {
            int x = x0 + i, y = y0 + j;
            unsigned color = 0;
            if (i < 192 && x >= 0 && y >= 0 && x < land_.size && y < land_.size) {
                Tile tile = land_.at(x, y);
                color = g[tile.ground];
                if (tile.object == TREE) color = 0x1a342f;
                if (tile.object == WALL) color = 0xd0a98a;
            }
            if (last != color) {
                if (last) r.rect(left + start * 2, top + j * 2, (i - start) * 2, 2, last);
                start = i;
                last = color;
            }
        }
    }
    for (int y = land_.junction(y0); y < y0 + 192; y += Terrain::spacing)
        for (int x = land_.junction(x0); x < x0 + 192; x += Terrain::spacing) {
            if (x < x0 || y < y0 || x >= land_.size || y >= land_.size || x < 0 || y < 0) continue;
            float u = left + (x - x0) * 2, a = top + (y - y0) * 2;
            bool lit = land_.at(x, y - 2).object == LIT;
            r.image(WHITE, u, a - 5, 10, 0x151226, 255, .785f);
            r.image(WHITE, u, a - 5, 7, lit ? ice : amber, 255, .785f);
        }
    r.image(SPARK, left + 192, top + 192, 20, 0xffffff);
    float x = cx + 121;
    char scratch[64];
    r.text(x, cy - 167, "Region", 15, cream);
    SDL_snprintf(scratch, sizeof(scratch), "%d  /  %d", int(run_.player.x) - land_.size / 2,
                 int(run_.player.y) - land_.size / 2);
    r.text(x, cy - 139, scratch, 10, dim);
    r.text(x, cy - 97, "White   You", 10, cream);
    r.text(x, cy - 75, "Gold    Unlit post", 10, amber);
    r.text(x, cy - 53, "Blue    Lit post", 10, ice);
    SDL_snprintf(scratch, sizeof(scratch), "Beacons lit    %d", run_.sites);
    r.text(x, cy + 5, scratch, 10, cream);
    SDL_snprintf(scratch, sizeof(scratch), "Rescued        %d", run_.rescued);
    r.text(x, cy + 27, scratch, 10, cream);
    r.text(x, cy + 88, "Follow the roads.", 10, dim);
    r.text(x, cy + 108, "Light a beacon to", 10, dim);
    r.text(x, cy + 126, "set a safe point.", 10, dim);
    r.text(x, cy + 174, "M   Close map", 10, amber);
}
