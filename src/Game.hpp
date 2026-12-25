#pragma once
#include "Renderer.hpp"
#include "Rules.hpp"

class Game
{
  public:
    Game() = default;
    ~Game();
    bool init();
    void run();

  private:
    enum Screen { HOME, CREATE_WORLD, LOAD_WORLD, SETTINGS, WORLD, LEAVE, EDITOR, AWARDS, CREDITS };
    enum Part { BODY, OUTFIT, HAIR, HAIR_COLOR, EYES, BEARD, HAT, GLASSES, PARTS };
    struct Look {
        int option[PARTS] = {};
    };
    Look character_, draft_;
    bool customized_ = false;
    int badges_ = 0;

    SDL_Window *window_ = nullptr;
    SDL_GLContext glContext_ = nullptr;
    bool ready_ = false, running_ = true;
    bool vsync_ = true, showFPS_ = false;
    int fps_ = 0;
    static constexpr int caps_[6] = {0, 60, 90, 120, 144, 240};
    int cap_ = 0, scaleIndex_ = 1, effects_ = 1;
    bool reducedMotion_ = false, damageText_ = true;
    float motion_ = 0;
    struct Enemy {
        int hp = -1;
        int damage = 38; // Damage taken from one volley
        int lastShot = -1;
        float hitTime = -100;
        float respawn = 0;
    };
    Enemy crowd_[288], boss_;
    int volley_ = 0;
    float lastReach_ = 0;
    bool strike(Enemy &e, float x, float y, float radius);
    void impact(const Enemy &e, float x, float y, bool boss);
    void fire();

    Renderer draw_;

    Screen screen_ = HOME;
    int selected_ = 0;
    float mouseX_ = 0, mouseY_ = 0;
    float clock_ = 0, shot_ = 0;
    float aim_ = 0, direction_ = 0;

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
    void drawPortrait();
    const char *optionName(int row);
    void loadCharacter();
    bool saveCharacter();
    void drawTitle(float x, float y);
    void drawBattle();
};
