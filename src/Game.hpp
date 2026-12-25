#pragma once
#include "Renderer.hpp"
#include "Rules.hpp"
#include "Terrain.hpp"

class Game
{
  public:
    Game() = default;
    ~Game();
    bool init();
    void run();

  private:
    enum Screen { HOME, CREATE_WORLD, LOAD_WORLD, SETTINGS, WORLD, LEAVE, EDITOR, AWARDS, CREDITS };
    enum Part { BODY, OUTFIT, HAIR, HAIR_COLOR, EYES, BEARD, HAT, GLASSES, SKIN, SCARF, PARTS };
    struct Look {
        int option[PARTS] = {0, 4, 4, 2, 5, 0, 0, 0, 1, 0};
    };
    Look character_, draft_;
    int column_ = 0;
    int badges_ = 0;

    SDL_Window *window_ = nullptr;
    SDL_GLContext glContext_ = nullptr;
    bool ready_ = false, running_ = true;
    bool vsync_ = true, showFPS_ = false;
    int fps_ = 0;
    static constexpr int caps_[6] = {0, 60, 90, 120, 144, 240};
    int cap_ = 0, scaleIndex_ = 1, effects_ = 1;
    bool damageText_ = true;

    enum Cue { CLICK, ACCEPT, BACK, SHOT, HIT, BREAK, BOSS_HIT, BOSS_DOWN, CUE_COUNT };
    struct Clip {
        SDL_AudioStream *stream = nullptr;
        float *samples = nullptr;
        int length = 0;
        float last = -1;
    };
    Clip sounds_[CUE_COUNT];
    SDL_AudioDeviceID device_ = 0;
    int volume_ = 7;
    void initAudio();
    void play(Cue cue);
    void closeAudio();

    float offsetX_ = 0, offsetY_ = 0, stepPhase_ = 0;
    bool moving_ = false, facingLeft_ = false;
    float playerX() const { return draw_.width * .66f + offsetX_; }
    float playerY() const { return draw_.height * .56f + offsetY_; }
    void movePlayer(float dx, float dy, float dt);
    float originX_ = 0, originY_ = 0;

    struct Enemy {
        int hp = -1;
        int damage = 38; // Damage taken from one volley
        int lastShot = -1;
        float hitTime = -100;
        float hitX = 0, hitY = 0, angle = 0;
        float respawn = 0;
    };
    Enemy crowd_[288], boss_;
    int volley_ = 0;
    float lastReach_ = 0;
    bool strike(Enemy &e, float x, float y, float radius);
    void impact(const Enemy &e, bool boss);
    void fire();

    Renderer draw_;

    Screen screen_ = HOME;
    int selected_ = 0;
    float mouseX_ = 0, mouseY_ = 0;
    float clock_ = 0, shot_ = 0;
    float aim_ = 0, direction_ = 0;

    static constexpr int unit = 26;
    static constexpr int maxSquad = 12;
    struct Point {
        float x = 0, y = 0;
    };
    struct Expedition {
        Point player, safe;
        int wood = 8, stone = 6, coins = 0, tonics = 2, guards = 3;
        int health = 100, weapon = 0, sites = 1, rescued = 0;
        bool rally = false;
    };
    struct Monster {
        Point pos;
        int hp = 0, kind = 0;
        float flash = 0;
        int lastHit = 0;
    };
    struct Trail {
        Point start, end;
        float timer = 0;
        unsigned color = 0;
    };
    Terrain land_;
    Expedition run_;
    Point squad_[maxSquad];
    Monster foes_[24];
    Trail trails_[48];
    int trailIndex_ = 0, slot_ = -1, tool_ = 0;
    float attackTime_ = 0, hurtTime_ = 0, spawnTime_ = 0, guardTime_ = 0, saveTime_ = 0;
    bool paused_ = false, mapOpen_ = false, saveFailed_ = false;
    char note_[120] = {};
    float noteTime_ = 0;

    void enterWorld(int slot);
    bool readRun();
    bool writeRun();
    void worldEvent(const SDL_Event &event);
    void updateWorld(float dt, float dx, float dy);
    void positionGuards();
    void moveUnit(Point &pos, float dx, float dy, bool enemy);
    void interact(int x, int y, bool remove = false);
    void build(int x, int y);
    void attack(Point target);
    void defend(Point from, float range, int damage);
    void damage(Monster &enemy, int damage);
    void trace(Point start, Point end, unsigned color);
    void tell(const char *message);
    void nearest(int &x, int &y);
    Point pointer();
    void drawWorld();
    void drawTile(int x, int y, float sx, float sy, Tile t);
    void drawObject(int x, int y, float sx, float sy, Tile t);
    void drawHud();
    void drawMap();

    World worlds_[3];
    World current_;
    char seedText_[12] = "";
    const char *error_ = "";
    char *folder_ = nullptr;

    void resize();
    void processEvents();
    void change(Screen screen);
    void select(int row);
    void activate();
    void edit(const char *text);
    int rows();
    int hit(float x, float y);

    void loadFiles();
    void saveSettings();
    bool saveWorld();
    int pendingDelete_ = -1;
    bool confirmDelete_ = false;
    void requestDelete(int slot);
    void finishDelete(bool remove);
    void worldName(char *name, int size, int seed);

    void choose(int step);
    bool adjustable(int row);
    float menuX();
    float uiScale();
    float menuY();
    float spacing();
    void drawMenu();
    void drawInfo();
    void drawRules();
    void drawBadges();
    void updateBadges();
    void drawCharacter(float x, float y, float pixel, const Look &look);
    void drawEditor();
    unsigned swatch(int part, int index);
    void editorPointer(float x, float y, bool click);
    void editorKey(SDL_Keycode key);
    void applyChoice();
    void drawLook(float x, float y, float pixel, const Look &look, int preview);
    void loadCharacter();
    bool saveCharacter();
    void drawTitle(float x, float y);
    void drawBattle();
};
