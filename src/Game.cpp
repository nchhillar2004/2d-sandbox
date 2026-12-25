#include "Game.hpp"
#include <glad/glad.h>
#include <math.h>

bool Game::init()
{
    SDL_SetHint(SDL_HINT_QUIT_ON_LAST_WINDOW_CLOSE, "0");
    if (!SDL_Init(SDL_INIT_VIDEO)) return false;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

    window_ =
        SDL_CreateWindow("Riftwatch", 1280, 720,
                         SDL_WINDOW_OPENGL | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (!window_) return false;

    glContext_ = SDL_GL_CreateContext(window_);
    if (!glContext_) {
        // The menu shaders only require 3.3.
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        glContext_ = SDL_GL_CreateContext(window_);
    }
    if (!glContext_ || !gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) return false;
    ready_ = true;
    if (!draw_.init()) return false;
    resize();

    folder_ = SDL_GetPrefPath("Solo", "Riftwatch");
    if (folder_) loadFiles();
    initAudio();
    if (!SDL_GL_SetSwapInterval(vsync_ ? 1 : 0)) {
        int interval = 0;
        SDL_GL_GetSwapInterval(&interval);
        vsync_ = interval != 0;
    }
    return true;
}

Game::~Game()
{
    closeAudio();
    SDL_free(folder_);
    if (ready_) draw_.close();
    if (glContext_) SDL_GL_DestroyContext(glContext_);
    if (window_) SDL_DestroyWindow(window_);
    SDL_Quit();
}

void Game::resize()
{
    int w, h;
    SDL_GetWindowSizeInPixels(window_, &w, &h);
    if (w > 0 && h > 0) draw_.resize(w, h);
}

void Game::run()
{
    Uint64 last = SDL_GetTicks(), fpsStart = last;
    int frames = 0;
    while (running_) {
        Uint64 frameStart = SDL_GetTicksNS();
        processEvents();
        if (!running_) break;
        Uint64 now = SDL_GetTicks();
        if (SDL_GetWindowFlags(window_) & SDL_WINDOW_MINIMIZED) {
            SDL_Delay(60);
            last = fpsStart = now;
            frames = 0;
            continue;
        }

        float dt = SDL_min((now - last) * .001f, .05f);
        last = now;
        clock_ += dt;
        const bool *keys = SDL_GetKeyboardState(nullptr);
        float dx = keys[SDL_SCANCODE_D] - keys[SDL_SCANCODE_A];
        float dy = keys[SDL_SCANCODE_S] - keys[SDL_SCANCODE_W];
        if (screen_ == WORLD) {
            updateWorld(dt, dx, dy);
            drawWorld();
        } else {
            movePlayer(dx, dy, dt);
            shot_ = SDL_max(0.f, shot_ - dt);
            drawBattle();
            drawMenu();
        }
        if (showFPS_) {
            char label[32];
            SDL_snprintf(label, sizeof(label), "%d FPS", fps_);
            draw_.rect(draw_.width - 72, 11, 60, 16, 0x080716, 215);
            draw_.center(draw_.width - 42, 19, label, 9, 0xf7eac5);
        }
        draw_.flush();
        SDL_GL_SwapWindow(window_);
        if (caps_[cap_] > 0) {
            Uint64 budget = 1000000000ULL / caps_[cap_];
            Uint64 elapsed = SDL_GetTicksNS() - frameStart;
            if (elapsed < budget) SDL_DelayPrecise(budget - elapsed);
        }
        frames++;
        if (now - fpsStart >= 500) {
            fps_ = int(frames * 1000 / (now - fpsStart));
            frames = 0;
            fpsStart = now;
        }
    }
}

void Game::processEvents()
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_QUIT) {
            if (screen_ == WORLD && !writeRun()) {
                paused_ = true;
                return;
            }
            running_ = false;
            return;
        }
        if (e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
            if (screen_ == WORLD) {
                if (!writeRun()) {
                    paused_ = true;
                    continue;
                }
            }
            if (screen_ != LEAVE) change(LEAVE);
        }
        if (e.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) resize();
        if (screen_ == WORLD) {
            worldEvent(e);
            continue;
        }
        if (e.type == SDL_EVENT_TEXT_INPUT) edit(e.text.text);

        if (e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            bool click = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
            if (click && e.button.button != SDL_BUTTON_LEFT) continue;
            int w, h;
            SDL_GetWindowSize(window_, &w, &h);
            if (w <= 0 || h <= 0) continue;
            mouseX_ = (click ? e.button.x : e.motion.x) * draw_.width / w;
            mouseY_ = (click ? e.button.y : e.motion.y) * draw_.height / h;
            if (screen_ == EDITOR) {
                editorPointer((mouseX_ - menuX()) / uiScale(),
                              (mouseY_ - draw_.height / 2) / uiScale(), click);
                continue;
            }
            if (pendingDelete_ >= 0) {
                float x = (mouseX_ - draw_.width / 2) / uiScale();
                float y = (mouseY_ - draw_.height / 2) / uiScale();
                if (click && y >= 8 && y < 35 && fabsf(x) > 4 && fabsf(x) < 103)
                    finishDelete(x > 0);
                continue;
            }
            int row = hit(mouseX_, mouseY_);
            if (screen_ == LOAD_WORLD) {
                float local = (mouseX_ - menuX()) / uiScale();
                if (local >= 203 && local < 245) {
                    int slot = hit(menuX() + 10 * uiScale(), mouseY_);
                    if (slot >= 0 && slot < 3 && worlds_[slot].name[0]) {
                        if (slot != selected_) select(slot);
                        if (click) requestDelete(slot);
                    }
                    continue;
                }
            }
            if (screen_ == HOME && mouseX_ > menuX() + 212 * uiScale())
                SDL_HideCursor();
            else
                SDL_ShowCursor();
            if (row >= 0) {
                if (click || (row != selected_ && screen_ != CREATE_WORLD)) select(row);
                if (click) {
                    if (adjustable(row) && mouseX_ < menuX() + 126 * uiScale())
                        choose(-1);
                    else
                        activate();
                }
            } else if (screen_ == HOME && mouseX_ > menuX() + 212 * uiScale()) {
                aim_ = atan2f(mouseY_ - playerY(), mouseX_ - playerX());
                if (click) fire();
            }
        }

        if (e.type != SDL_EVENT_KEY_DOWN) continue;
        SDL_Keycode key = e.key.key;
        if (pendingDelete_ >= 0) {
            if (e.key.repeat) continue;
            if (key == SDLK_ESCAPE)
                finishDelete(false);
            else if (key == SDLK_LEFT || key == SDLK_RIGHT || key == SDLK_TAB) {
                confirmDelete_ = !confirmDelete_;
                play(CLICK);
            } else if (key == SDLK_RETURN || key == SDLK_KP_ENTER)
                finishDelete(confirmDelete_);
            continue;
        }
        if (screen_ == LOAD_WORLD && key == SDLK_DELETE && !e.key.repeat) {
            requestDelete(selected_);
            continue;
        }
        if (screen_ == EDITOR) {
            if (!e.key.repeat || key == SDLK_LEFT || key == SDLK_RIGHT || key == SDLK_UP ||
                key == SDLK_DOWN)
                editorKey(key);
            continue;
        }
        if (key == SDLK_BACKSPACE && screen_ == CREATE_WORLD && selected_ < 2) {
            char *s = selected_ == 0 ? current_.name : seedText_;
            int n = int(SDL_strlen(s));
            if (n > 0) s[n - 1] = 0;
            error_ = "";
        }
        if (e.key.repeat) continue;
        if (key == SDLK_ESCAPE) {
            play(BACK);
            change(screen_ == HOME ? LEAVE : HOME);
        }
        if (adjustable(selected_) && (key == SDLK_LEFT || key == SDLK_RIGHT))
            choose(key == SDLK_LEFT ? -1 : 1);
        if (key == SDLK_UP || (screen_ == LEAVE && key == SDLK_LEFT))
            select((selected_ + rows() - 1) % rows());
        if (key == SDLK_DOWN || key == SDLK_TAB || (screen_ == LEAVE && key == SDLK_RIGHT))
            select((selected_ + 1) % rows());
        if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
            if (screen_ == CREATE_WORLD && selected_ < 2)
                select(selected_ + 1);
            else
                activate();
        }
    }
}
