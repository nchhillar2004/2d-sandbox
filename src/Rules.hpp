#pragma once

// The order is part of the save format. Append new modes at the end.
enum Difficulty { PEACEFUL, EXPLORER, SURVIVOR, NIGHTMARE, HELLBOUND };
enum MapSize { SMALL_WORLD, MEDIUM_WORLD, LARGE_WORLD };
constexpr int worldTiles[] = {2048, 4096, 8192};
constexpr const char *sizeName[] = {"Small", "Medium", "Large"};

struct Rules {
    const char *name;
    float hero;      // Multiplier for max HP and damage
    float enemy;     // Multiplier for max HP and damage
    float loot;      // Enemy drops
    float resources; // Harvest yield
    float killXP;
    int lossPercent;
    int maxLives; // -1 unlimited, 0 no spare lives, positive includes current life
    bool hostile;
    bool mortal;
    bool achievements;
    bool exploreLife;
    bool bossLife;
};

//                     Hero  Foe  Drop Farm   XP Loss Lives  Aggro  Dies   Awards Explore Boss
constexpr Rules modes[] = {
    {"Peaceful", 1, 1, 1, 1, 1, 0, -1, false, false, false, false, false},
    {"Explorer", 1.1f, .9f, 1.1f, 1.1f, 1, 0, -1, true, true, true, false, false},
    {"Survivor", 1, 1, 1, 1, 1, 50, 8, true, true, true, true, true},
    {"Nightmare", .9f, 1.1f, .9f, 1, 1.2f, 80, 3, true, true, true, false, true},
    {"Hellbound", .8f, 1.2f, 1, 1, 1.5f, 0, 0, true, true, true, false, false}};

enum DeathResult { IMMORTAL, RESPAWN_AT_SAFE_POINT, RUN_ENDED };
enum LifeSource { EXPLORATION, BOSS_FIGHT };

struct World {
    char name[32] = "";
    int seed = 0;
    int size = MEDIUM_WORLD;
    int difficulty = SURVIVOR;
    int lives = 8;

    void start(int level)
    {
        difficulty = level;
        lives = modes[level].maxLives;
    }

    bool gainLife(LifeSource source)
    {
        const Rules &rules = modes[difficulty];
        if (lives <= 0 || lives >= rules.maxLives) return false;
        if (source == EXPLORATION && !rules.exploreLife) return false;
        if (source == BOSS_FIGHT && !rules.bossLife) return false;
        lives++;
        return true;
    }

    DeathResult onDeath()
    {
        if (!modes[difficulty].mortal) return IMMORTAL;
        if (lives > 0) lives--;
        if (lives == 0) return RUN_ENDED;
        return RESPAWN_AT_SAFE_POINT;
    }
};
