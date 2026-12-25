#include "Game.hpp"
#include <limits.h>

void Game::loadFiles()
{
    char *path = nullptr;
    SDL_asprintf(&path, "%sdisplay.txt", folder_);
    char *data = (char *)SDL_LoadFile(path, nullptr);
    if (data && SDL_strlen(data) >= 2) {
        vsync_ = data[0] == '1';
        showFPS_ = data[1] == '1';
    }
    if (data && SDL_strlen(data) >= 6) {
        cap_ = SDL_clamp(data[2] - '0', 0, 5);
        scaleIndex_ = SDL_clamp(data[3] - '0', 0, 3);
        effects_ = SDL_clamp(data[4] - '0', 0, 2);
        // The old seven-digit file had a motion toggle before damage numbers.
        damageText_ = data[SDL_strlen(data) == 7 ? 6 : 5] == '1';
        if (SDL_strlen(data) >= 8 && data[6] == 'V') {
            int n = SDL_atoi(data + 7);
            if (n >= 0 && n <= 10) volume_ = n;
        }
    }
    SDL_free(data);
    SDL_free(path);
    loadCharacter();

    for (int i = 0; i < 3; i++) {
        SDL_asprintf(&path, "%sworld%d.txt", folder_, i);
        data = (char *)SDL_LoadFile(path, nullptr);
        SDL_free(path);
        if (!data) continue;

        // Older saves contain only a seed and a name.
        char *name = SDL_strchr(data, '\n');
        if (name && name[1]) {
            name++;
            World world;
            world.seed = SDL_atoi(data);
            char *extra = SDL_strchr(name, '\n');
            bool valid = true;
            if (extra) {
                *extra++ = 0;
                if (*extra) {
                    int mode = 0, size = 0;
                    valid = SDL_sscanf(extra, "RW2 %d %d", &mode, &size) == 2 && mode >= PEACEFUL &&
                            mode <= HELLBOUND && size >= SMALL_WORLD && size <= LARGE_WORLD;
                    if (valid) {
                        world.start(mode);
                        world.size = size;
                    }
                }
            }
            if (valid) {
                SDL_strlcpy(world.name, name, sizeof(world.name));
                worlds_[i] = world;
            }
        }
        SDL_free(data);
    }

    if (SDL_asprintf(&path, "%sbadges.txt", folder_) >= 0) {
        data = (char *)SDL_LoadFile(path, nullptr);
        if (data && data[0] >= '0' && data[0] <= '7') badges_ = data[0] - '0';
        SDL_free(data);
        SDL_free(path);
    }
    updateBadges();
}

void Game::updateBadges()
{
    // These milestones can be derived from local saves, including older worlds.
    // Never take away earned badges when a world is deleted.
    for (const World &world : worlds_) {
        if (!world.name[0] || !modes[world.difficulty].achievements) continue;
        badges_ |= 1;
        if (world.size == LARGE_WORLD) badges_ |= 2;
        if (world.difficulty == HELLBOUND) badges_ |= 4;
    }
}

void Game::saveSettings()
{
    char *path = nullptr;
    if (!folder_ || SDL_asprintf(&path, "%sdisplay.txt", folder_) < 0) return;
    char flags[16];
    SDL_snprintf(flags, sizeof(flags), "%d%d%d%d%d%dV%d", vsync_, showFPS_, cap_, scaleIndex_,
                 effects_, damageText_, volume_);
    if (!SDL_SaveFile(path, flags, SDL_strlen(flags))) error_ = "COULD NOT SAVE SETTINGS";
    SDL_free(path);
}

bool Game::saveWorld()
{
    long long number = SDL_strtoll(seedText_, nullptr, 10);
    if (!seedText_[0] || number < 0 || number > INT_MAX) {
        error_ = "SEED MUST BE 0 TO 2147483647";
        return false;
    }
    current_.seed = int(number);
    error_ = "COULD NOT SAVE WORLD";
    if (!folder_) return false;

    for (int i = 0; i < 3; i++) {
        if (worlds_[i].name[0]) continue;
        char *path = nullptr;
        if (SDL_asprintf(&path, "%sworld%d.txt", folder_, i) < 0) return false;
        if (SDL_GetPathInfo(path, nullptr)) {
            SDL_free(path);
            continue;
        }
        if (!current_.name[0]) worldName(current_.name, sizeof(current_.name), current_.seed);
        char text[96];
        SDL_snprintf(text, sizeof(text), "%d\n%s\nRW2 %d %d", current_.seed, current_.name,
                     current_.difficulty, current_.size);
        bool saved = SDL_SaveFile(path, text, SDL_strlen(text));
        SDL_free(path);
        if (saved) {
            slot_ = i;
            worlds_[i] = current_;
            updateBadges();
        }
        return saved;
    }
    error_ = "ALL THREE SLOTS ARE IN USE";
    return false;
}

// Seeded names are stable. Walk to the next unused combination on a collision.
void Game::worldName(char *name, int size, int seed)
{
    const char *first[] = {"Ashen",   "Silent", "Hollow", "Ivory",
                           "Crimson", "Sunken", "Frost",  "Gilded"};
    const char *last[] = {"Vale", "Reach", "Haven", "Marsh", "Depths", "Wilds", "Grove", "Rift"};
    for (int i = 0; i < 64; i++) {
        int k = (seed % 64 + i) % 64;
        SDL_snprintf(name, size, "%s %s", first[k / 8], last[k % 8]);
        bool used = false;
        for (const World &world : worlds_)
            if (!SDL_strcasecmp(world.name, name)) used = true;
        if (!used) return;
    }
}

void Game::requestDelete(int slot)
{
    if (slot < 0 || slot >= 3 || !worlds_[slot].name[0]) return;
    pendingDelete_ = slot;
    confirmDelete_ = false;
    play(CLICK);
}

void Game::finishDelete(bool remove)
{
    int slot = pendingDelete_;
    pendingDelete_ = -1;
    if (slot < 0 || slot >= 3) return;
    select(slot);
    play(BACK);
    if (!remove || !folder_) return;
    char *path = nullptr;
    error_ = "Could not delete world";
    // Archive progress before removing its source slot.
    if (SDL_asprintf(&path, "%sbadges.txt", folder_) < 0) return;
    char flags = char('0' + badges_);
    bool saved = SDL_SaveFile(path, &flags, 1);
    SDL_free(path);
    if (!saved || SDL_asprintf(&path, "%sworld%d.txt", folder_, slot) < 0) return;
    if (SDL_RemovePath(path)) {
        worlds_[slot] = World{};
        error_ = "";
    }
    SDL_free(path);
}

// The menu still reads the three-line header. Old slots start with a fresh keep.
void Game::enterWorld(int slot)
{
    slot_ = slot;
    land_.start(worldTiles[current_.size], current_.seed);
    run_ = {};
    float center = land_.size / 2 + .5f;
    run_.player = run_.safe = {center, center};
    run_.health = int(100 * modes[current_.difficulty].hero + .5f);
    if (!readRun()) {
        error_ = "Cannot read world progress";
        slot_ = -1;
        return;
    }
    if (modes[current_.difficulty].maxLives >= 0 && run_.health == 0) {
        error_ = "This run has ended";
        slot_ = -1;
        return;
    }
    for (Monster &m : foes_)
        m = {};
    for (Trail &t : trails_)
        t = {};
    positionGuards();
    attackTime_ = hurtTime_ = guardTime_ = saveTime_ = 0;
    spawnTime_ = 5;
    tool_ = 0;
    shot_ = 0;
    paused_ = mapOpen_ = saveFailed_ = facingLeft_ = false;
    change(WORLD);
    tell(run_.weapon ? "M  Map    F  Rally    Esc  Controls"
                     : "Open the chest to your left for a bow");
}

bool Game::readRun()
{
    char *path = nullptr;
    if (!folder_ || SDL_asprintf(&path, "%sworld%d.txt", folder_, slot_) < 0) return false;
    char *text = (char *)SDL_LoadFile(path, nullptr);
    SDL_free(path);
    if (!text) return false;
    char *header = SDL_strstr(text, "\nRW2 ");
    char *p = header ? SDL_strchr(header + 1, '\n') : nullptr;
    if (!p || SDL_strncmp(p, "\nRUN1 ", 6)) {
        bool legacy = !p || !p[1];
        SDL_free(text);
        return legacy;
    }
    int rally = 0, count = 0;
    Expedition &a = run_;
    int fields = SDL_sscanf(p + 6, "%f %f %f %f %d %d %d %d %d %d %d %d %d %d %d %d", &a.player.x,
                            &a.player.y, &a.safe.x, &a.safe.y, &a.wood, &a.stone, &a.coins,
                            &a.tonics, &a.guards, &a.health, &a.weapon, &a.sites, &a.rescued,
                            &rally, &current_.lives, &count);
    bool ok = fields == 16 && a.guards >= 0 && a.guards <= maxSquad && count >= 0 &&
              count <= land_.size * land_.size && a.player.x >= 0 && a.player.x < land_.size &&
              a.player.y >= 0 && a.player.y < land_.size && a.safe.x >= 0 &&
              a.safe.x < land_.size && a.safe.y >= 0 && a.safe.y < land_.size && a.health >= 0 &&
              a.weapon >= 0 && a.weapon <= 2;
    a.rally = rally != 0;
    p += 6;
    for (int i = 0; ok && i < count; i++) {
        p = SDL_strchr(p, '\n');
        int x, y, g, o;
        if (!p || SDL_sscanf(++p, "%d %d %d %d", &x, &y, &g, &o) != 4 || x < 0 || x >= land_.size ||
            y < 0 || y >= land_.size || g < 0 || g >= GROUND_COUNT || o < 0 || o >= OBJECT_COUNT) {
            ok = false;
            break;
        }
        land_.edits.push_back({x, y, {Uint8(g), Uint8(o)}});
    }
    SDL_free(text);
    return ok && !land_.blocked(a.player.x, a.player.y);
}

bool Game::writeRun()
{
    if (slot_ < 0 || !folder_) return false;
    char *path = nullptr, *temp = nullptr;
    saveFailed_ = true;
    saveTime_ = 0;
    if (SDL_asprintf(&path, "%sworld%d.txt", folder_, slot_) < 0) return false;
    SDL_asprintf(&temp, "%s.tmp", path);
    SDL_IOStream *f = temp ? SDL_IOFromFile(temp, "wb") : nullptr;
    Expedition &a = run_;
    bool ok = false;
    if (f) {
        ok =
            SDL_IOprintf(
                f,
                "%d\n%s\nRW2 %d %d\nRUN1 %.6f %.6f %.6f %.6f %d %d %d %d %d %d %d %d %d %d %d %d\n",
                current_.seed, current_.name, current_.difficulty, current_.size, a.player.x,
                a.player.y, a.safe.x, a.safe.y, a.wood, a.stone, a.coins, a.tonics, a.guards,
                a.health, a.weapon, a.sites, a.rescued, int(a.rally), current_.lives,
                int(land_.edits.size())) > 0;
        for (const Edit &e : land_.edits) {
            if (!ok) break;
            ok = SDL_IOprintf(f, "%d %d %d %d\n", e.x, e.y, e.tile.ground, e.tile.object) > 0;
        }
        if (!SDL_CloseIO(f)) ok = false;
        if (ok) ok = SDL_RenamePath(temp, path);
    }
    SDL_free(temp);
    SDL_free(path);
    if (ok) worlds_[slot_] = current_;
    saveFailed_ = !ok;
    return ok;
}
