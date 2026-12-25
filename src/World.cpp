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
    if (data && SDL_strlen(data) >= 7) {
        cap_ = SDL_clamp(data[2] - '0', 0, 5);
        scaleIndex_ = SDL_clamp(data[3] - '0', 0, 3);
        effects_ = SDL_clamp(data[4] - '0', 0, 2);
        reducedMotion_ = data[5] == '1';
        damageText_ = data[6] == '1';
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

    updateBadges();
}

void Game::updateBadges()
{
    // These milestones can be derived from local saves, including older worlds.
    badges_ = 0;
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
    char flags[7] = {char('0' + vsync_),      char('0' + showFPS_), char('0' + cap_),
                     char('0' + scaleIndex_), char('0' + effects_), char('0' + reducedMotion_),
                     char('0' + damageText_)};
    if (!SDL_SaveFile(path, flags, sizeof(flags))) error_ = "COULD NOT SAVE SETTINGS";
    SDL_free(path);
}

bool Game::saveWorld()
{
    if (!current_.name[0]) {
        error_ = "ENTER A NAME";
        return false;
    }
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
        char text[96];
        SDL_snprintf(text, sizeof(text), "%d\n%s\nRW2 %d %d", current_.seed, current_.name,
                     current_.difficulty, current_.size);
        bool saved = SDL_SaveFile(path, text, SDL_strlen(text));
        SDL_free(path);
        if (saved) {
            worlds_[i] = current_;
            updateBadges();
        }
        return saved;
    }
    error_ = "ALL THREE SLOTS ARE IN USE";
    return false;
}
