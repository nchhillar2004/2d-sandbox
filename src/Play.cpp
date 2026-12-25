#include "Game.hpp"
#include <math.h>

void Game::tell(const char *message)
{
    SDL_strlcpy(note_, message, sizeof(note_));
    noteTime_ = 3;
}

Game::Point Game::pointer()
{
    return {run_.player.x + (mouseX_ - draw_.width / 2) / unit,
            run_.player.y + (mouseY_ - draw_.height / 2) / unit};
}

void Game::nearest(int &x, int &y)
{
    Point p = run_.player;
    float best = 3.25f;
    x = y = -1;
    for (int j = int(p.y) - 3; j <= int(p.y) + 3; j++)
        for (int i = int(p.x) - 3; i <= int(p.x) + 3; i++) {
            int o = land_.at(i, j).object;
            if (o == LIT && int(run_.safe.x) == i && int(run_.safe.y) == j + 2) continue;
            if (o == EMPTY || o == WALL || o == GATE || o == OPEN_CHEST || o == BANNER ||
                o == TOWER)
                continue;
            float d = hypotf(i + .5f - p.x, j + .5f - p.y);
            if (d < best) {
                best = d;
                x = i;
                y = j;
            }
        }
}

void Game::worldEvent(const SDL_Event &e)
{
    if (e.type == SDL_EVENT_WINDOW_FOCUS_LOST) paused_ = true;
    if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
        SDL_Keycode k = e.key.key;
        if (k == SDLK_ESCAPE && run_.health > 0) {
            if (mapOpen_)
                mapOpen_ = false;
            else
                paused_ = !paused_;
            play(BACK);
            return;
        }
        if (paused_) {
            if (k == SDLK_RETURN && writeRun()) change(HOME);
            return;
        }
        if (k == SDLK_M) {
            mapOpen_ = !mapOpen_;
            play(CLICK);
            return;
        }
        if (mapOpen_ || run_.health <= 0) return;
        if (k >= SDLK_1 && k <= SDLK_6) {
            tool_ = k - SDLK_1;
            play(CLICK);
        }
        if (k == SDLK_E) {
            int x, y;
            nearest(x, y);
            if (x >= 0)
                interact(x, y);
            else
                tell("Move closer to interact");
        }
        if (k == SDLK_F) {
            run_.rally = !run_.rally;
            positionGuards();
            tell(run_.rally ? "Squad following" : "Squad holding the safe point");
            play(ACCEPT);
        }
        if (k == SDLK_H) {
            run_.player = run_.safe;
            positionGuards();
            tell("Returned to your safe point");
            play(ACCEPT);
        }
        if (k == SDLK_Q) {
            int hp = int(modes[current_.difficulty].hero * 100 + .5f);
            if (run_.tonics > 0 && run_.health < hp) {
                run_.tonics--;
                run_.health = SDL_min(hp, run_.health + 40);
                tell("Used a healing tonic");
                play(ACCEPT);
            } else
                tell(run_.tonics ? "Already at full health" : "No tonics");
        }
    }
    if (paused_ || mapOpen_ || run_.health <= 0) return;
    if (e.type == SDL_EVENT_MOUSE_MOTION || e.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        int w, h;
        SDL_GetWindowSize(window_, &w, &h);
        if (!w || !h) return;
        bool click = e.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        mouseX_ = (click ? e.button.x : e.motion.x) * draw_.width / w;
        mouseY_ = (click ? e.button.y : e.motion.y) * draw_.height / h;
        if (!click) return;
        Point target = pointer();
        int x = int(floorf(target.x)), y = int(floorf(target.y));
        if (e.button.button == SDL_BUTTON_RIGHT) interact(x, y, true);
        if (e.button.button != SDL_BUTTON_LEFT) return;
        float left = draw_.width / 2 - 117;
        if (mouseY_ >= draw_.height - 44 && mouseX_ >= left && mouseX_ < left + 234) {
            tool_ = int((mouseX_ - left) / 39);
            play(CLICK);
        } else if (tool_ < 2)
            attack(target);
        else
            build(x, y);
    }
}

void Game::interact(int x, int y, bool remove)
{
    Expedition &a = run_;
    if (hypotf(x + .5f - a.player.x, y + .5f - a.player.y) > 3.25f) {
        tell("Out of reach");
        return;
    }
    Tile t = land_.at(x, y);
    int original = t.object;
    const Rules &rules = modes[current_.difficulty];
    int hp = int(100 * rules.hero + .5f);
    int yield = int(10 * rules.resources + .5f);
    switch (t.object) {
    case CHEST:
        a.wood += 6;
        a.stone += 4;
        a.tonics += 2;
        a.coins += 10;
        if (!a.weapon) {
            a.weapon = 1;
            tell("Found a bow, supplies, 2 tonics and 10 gold");
        } else if (a.weapon == 1 && land_.site(x, y) != 0) {
            a.weapon = 2;
            tell("Found a storm bow and supplies");
        } else
            tell("6 wood, 4 stone, 2 tonics and 10 gold");
        t.object = OPEN_CHEST;
        break;
    case TREE:
        a.wood += yield;
        t.object = EMPTY;
        tell("Collected timber");
        break;
    case BOULDER:
        a.stone += yield;
        t.object = EMPTY;
        tell("Mined stone");
        break;
    case RUBBLE:
        a.stone += 2;
        t.object = EMPTY;
        tell("Salvaged 2 stone");
        break;
    case SMITH:
        if (a.coins >= 15 && a.guards < maxSquad) {
            a.guards++;
            a.coins -= 15;
            positionGuards();
            tell("Quartermaster recruited a soldier");
        } else
            tell(a.guards >= maxSquad ? "Squad is full"
                                      : "Quartermaster needs 15 gold per recruit");
        play(CLICK);
        return;
    case HEALER:
        a.health = hp;
        tell("Healer restored your health");
        play(ACCEPT);
        return;
    case CAPTIVE:
        a.rescued++;
        a.coins += 8;
        if (a.guards < maxSquad) {
            a.guards++;
            positionGuards();
            tell("Rescued a soldier. F to rally.");
        } else
            tell("Survivor rescued. Squad full.");
        t.object = EMPTY;
        break;
    case LIT:
    case BEACON: {
        int cx = land_.junction(x), cy = land_.junction(y);
        if (t.object == BEACON) {
            a.sites++;
            current_.gainLife(EXPLORATION);
        }
        a.safe = {cx + .5f, cy + .5f};
        a.health = hp;
        t.object = LIT;
        if (!a.rally) positionGuards();
        tell("Safe point set. Press H to return.");
        break;
    }
    case FIREPIT:
        if (!remove) {
            a.health = hp;
            tell("Rested at the fire");
            play(ACCEPT);
            return;
        }
        break;
    case WALL:
    case GATE:
    case TOWER:
    case BANNER:
    case OPEN_CHEST:
        break;
    case EMPTY:
        if (remove && t.ground == PLANK &&
            (fabsf(x + .5f - a.player.x) > .75f || fabsf(y + .5f - a.player.y) > .75f)) {
            a.wood++;
            t.ground = Uint8(land_.underPlanks(x, y));
            tell("Recovered a plank");
        } else
            return;
        break;
    default:
        return;
    }
    if (original == WALL || original == GATE || original == TOWER || original == BANNER ||
        original == FIREPIT || original == OPEN_CHEST) {
        if (!remove) return;
        if (t.object == WALL || t.object == TOWER)
            a.stone += 2;
        else
            a.wood++;
        t.object = EMPTY;
        tell("Dismantled");
    }
    land_.set(x, y, t);
    play(t.object == EMPTY ? BREAK : ACCEPT);
}

void Game::build(int x, int y)
{
    Expedition &a = run_;
    if (x < 0 || y < 0 || x >= land_.size || y >= land_.size ||
        hypotf(x + .5f - a.player.x, y + .5f - a.player.y) > 3.25f) {
        tell("Build within three tiles");
        return;
    }
    Tile t = land_.at(x, y);
    if ((t.object != EMPTY && t.object != RUBBLE) || (t.ground == WATER && tool_ != 4)) {
        tell("Clear this tile first");
        return;
    }
    bool repair = tool_ == 2 && t.object == RUBBLE;
    if (tool_ != 4 && ((fabsf(x + .5f - a.player.x) < .75f && fabsf(y + .5f - a.player.y) < .75f) ||
                       (x == land_.junction(x) && y == land_.junction(y)))) {
        tell("Keep this space clear");
        return;
    }
    int wood[] = {0, 0, 0, 3, 1, 5}, stone[] = {0, 0, repair ? 1 : 3, 0, 0, 6};
    int object[] = {EMPTY, EMPTY, WALL, GATE, EMPTY, TOWER};
    if (tool_ == 4 && t.ground == PLANK) return;
    if (tool_ != 4) {
        for (const Monster &m : foes_)
            if (m.hp > 0 && int(m.pos.x) == x && int(m.pos.y) == y) {
                tell("Tile occupied");
                return;
            }
        for (int i = 0; i < a.guards; i++)
            if (int(squad_[i].x) == x && int(squad_[i].y) == y) {
                tell("Tile occupied");
                return;
            }
    }
    if (a.wood < wood[tool_] || a.stone < stone[tool_]) {
        tell("Not enough materials");
        return;
    }
    a.wood -= wood[tool_];
    a.stone -= stone[tool_];
    if (tool_ == 4) t.ground = PLANK;
    t.object = object[tool_];
    land_.set(x, y, t);
    play(ACCEPT);
    tell(repair ? "Repaired the breach" : "Built");
}

void Game::positionGuards()
{
    Point p = run_.rally ? run_.player : run_.safe;
    for (int i = 0; i < run_.guards; i++) {
        float a = i * 6.2831853f / run_.guards + .23f;
        Point target = {p.x + cosf(a) * 2.9f, p.y + sinf(a) * 2.9f};
        squad_[i] = land_.blocked(target.x, target.y) ? p : target;
    }
}

void Game::moveUnit(Point &pos, float dx, float dy, bool enemy)
{
    float pad = .22f;
    float x = pos.x + dx, y = pos.y + dy;
    for (int i = -1; i <= 1; i += 2)
        if (land_.blocked(x + (dx > 0 ? pad : -pad), pos.y + i * pad, enemy)) x = pos.x;
    for (int i = -1; i <= 1; i += 2)
        if (land_.blocked(x + i * pad, y + (dy > 0 ? pad : -pad), enemy)) y = pos.y;
    pos = {x, y};
}

void Game::trace(Point start, Point end, unsigned color)
{
    trails_[trailIndex_] = {start, end, .135f, color};
    trailIndex_ = (trailIndex_ + 1) % 48;
}
void Game::damage(Monster &m, int amount)
{
    m.hp -= amount;
    m.flash = .23f;
    m.lastHit = amount;
    if (m.hp <= 0) {
        run_.coins += int(modes[current_.difficulty].loot * 10 + .5f);
        play(BREAK);
    } else
        play(HIT);
}

void Game::attack(Point target)
{
    if (attackTime_ > 0) return;
    bool bow = tool_ == 1;
    if (bow && !run_.weapon) {
        tell("Find a bow in a chest");
        return;
    }
    Point start = run_.player, end = start;
    float angle = atan2f(target.y - start.y, target.x - start.x);
    facingLeft_ = target.x < start.x;
    attackTime_ = bow ? .25f : .32f;
    play(SHOT);
    for (float d = .15f; d <= (bow ? 16.f : 2.35f); d += .15f) {
        Point next = {start.x + cosf(angle) * d, start.y + sinf(angle) * d};
        Tile tile = land_.at(int(floorf(next.x)), int(floorf(next.y)));
        if (tile.object == WALL || tile.object == BOULDER || tile.object == TREE ||
            tile.object == TOWER)
            break;
        end = next;
        for (Monster &m : foes_)
            if (m.hp > 0 && hypotf(m.pos.x - end.x, m.pos.y - end.y) < (bow ? .55f : 1.05f)) {
                int power = bow ? (run_.weapon == 2 ? 62 : 35) : 52;
                damage(m, int(power * modes[current_.difficulty].hero + .5f));
                trace(start, m.pos, bow ? 0xffd374 : 0x79eeff);
                return;
            }
    }
    trace(start, end, bow ? 0xffd374 : 0x79eeff);
}

// Only defenders fire automatically. Player attacks use the mouse direction.
void Game::defend(Point from, float range, int amount)
{
    Monster *target = nullptr;
    for (Monster &m : foes_) {
        if (m.hp <= 0) continue;
        float d = hypotf(m.pos.x - from.x, m.pos.y - from.y);
        if (d < range) {
            range = d;
            target = &m;
        }
    }
    if (!target) return;
    trace(from, target->pos, 0xffb445);
    damage(*target, amount);
}

void Game::updateWorld(float dt, float dx, float dy)
{
    moving_ = false;
    if (paused_ || mapOpen_ || run_.health == 0) return;
    const Rules &rules = modes[current_.difficulty];
    Point &p = run_.player;
    float length = hypotf(dx, dy);
    if (length > 0) {
        float speed = 5.7f * dt / length;
        Point prev = p;
        moveUnit(p, dx * speed, dy * speed, false);
        float dist = hypotf(p.x - prev.x, p.y - prev.y);
        moving_ = dist > 0;
        if (p.x != prev.x) facingLeft_ = p.x < prev.x;
        stepPhase_ += dist * 2.8f;
    }
    noteTime_ -= dt;
    attackTime_ -= dt;
    hurtTime_ -= dt;
    guardTime_ -= dt;
    for (Trail &t : trails_)
        t.timer -= dt;
    saveTime_ += dt;
    if (saveTime_ > 20) writeRun();

    for (int i = 0; i < run_.guards; i++) {
        Point &g = squad_[i];
        if (run_.rally) {
            float a = i * 6.2831853f / run_.guards + .6f;
            float vx = p.x + 2.2f * cosf(a) - g.x, vy = p.y + 2.2f * sinf(a) - g.y;
            float d = hypotf(vx, vy);
            if (d > 8)
                g = p;
            else if (d > .15f)
                moveUnit(g, vx * dt * 6.2f / d, vy * dt * 6.2f / d, false);
        }
        if (guardTime_ <= 0 && hypotf(g.x - p.x, g.y - p.y) < 21) defend(g, 6, 18);
    }
    if (guardTime_ <= 0) {
        guardTime_ = .9f;
        for (int y = int(p.y) - 12; y <= int(p.y) + 12; y++)
            for (int x = int(p.x) - 17; x <= int(p.x) + 17; x++)
                if (land_.at(x, y).object == TOWER) defend({x + .5f, y + .5f}, 8, 27);
    }
    if (!rules.hostile) return;
    spawnTime_ -= dt;
    if (spawnTime_ <= 0) {
        spawnTime_ = 2.65f;
        for (Monster &m : foes_)
            if (m.hp <= 0 && m.flash <= 0) {
                float angle = SDL_rand(628) * .01f;
                float distance = 13;
                Point pos = {p.x + distance * cosf(angle), p.y + distance * sinf(angle)};
                if (land_.blocked(pos.x, pos.y, true) ||
                    hypotf(pos.x - run_.safe.x, pos.y - run_.safe.y) < 10)
                    continue;
                int kind = SDL_rand(3);
                m = {pos, int((55 + kind * 22) * rules.enemy + .5f), kind, 0};
                break;
            }
    }
    for (Monster &m : foes_) {
        m.flash -= dt;
        if (m.hp <= 0) continue;
        float vx = p.x - m.pos.x, vy = p.y - m.pos.y, d = hypotf(vx, vy);
        if (d > 25) {
            m.hp = 0;
            continue;
        }
        if (d > .8f) {
            if (d > 1.2f) {
                land_.routeTo(int(p.x), int(p.y));
                int step = land_.nextStep(int(m.pos.x), int(m.pos.y));
                if (!step) continue;
                vx = int(m.pos.x) + .5f - m.pos.x;
                vy = int(m.pos.y) + .5f - m.pos.y;
                if (SDL_abs(step) == 1)
                    vx += step;
                else
                    vy += step / 2;
                d = hypotf(vx, vy);
            }
            float speed = (2.65f - .38f * m.kind) * dt / d;
            moveUnit(m.pos, vx * speed, vy * speed, true);
        } else if (hurtTime_ <= 0 && hypotf(p.x - run_.safe.x, p.y - run_.safe.y) > 2.5f) {
            hurtTime_ = .8f;
            run_.health -= int((12 + 4 * m.kind) * rules.enemy + .5f);
            play(HIT);
            if (run_.health <= 0) {
                run_.health = 0;
                if (current_.onDeath() == RESPAWN_AT_SAFE_POINT) {
                    p = run_.safe;
                    run_.health = int(100 * rules.hero + .5f);
                    run_.wood = run_.wood * (100 - rules.lossPercent) / 100;
                    run_.stone = run_.stone * (100 - rules.lossPercent) / 100;
                    run_.coins = run_.coins * (100 - rules.lossPercent) / 100;
                    run_.tonics = run_.tonics * (100 - rules.lossPercent) / 100;
                    positionGuards();
                    tell("Revived at the safe point");
                } else
                    paused_ = true;
                writeRun();
                return;
            }
        }
    }
}
