#include "Terrain.hpp"
#include <math.h>

void Terrain::start(int width, int worldSeed)
{
    goalX = -1;
    size = width;
    seed = worldSeed;
    edits.clear();
    for (auto &row : cache)
        for (Chunk &c : row)
            c.x = -1;
}

// A location always gives the same result, in any order of exploration.
unsigned Terrain::hash(int x, int y) const
{
    unsigned n = x * 0x8da6b343u ^ y * 0xd8163841u ^ unsigned(seed) * 0xcb1ab31fu;
    n = (n ^ (n >> 16)) * 0x7feb352du;
    n = (n ^ (n >> 15)) * 0x846ca68bu;
    return n ^ (n >> 16);
}

static float mix(float a, float b, float t)
{
    return a + (b - a) * t * t * (3 - 2 * t);
}

float Terrain::noise(int x, int y, int scale) const
{
    int i = x / scale, j = y / scale;
    float u = (x % scale) / float(scale), v = (y % scale) / float(scale);
    float top = mix(hash(i, j) & 255, hash(i + 1, j) & 255, u);
    float bottom = mix(hash(i, j + 1) & 255, hash(i + 1, j + 1) & 255, u);
    return mix(top, bottom, v) / 255;
}

int Terrain::junction(int coordinate) const
{
    return size / 2 + int(roundf((coordinate - size / 2) / float(spacing))) * spacing;
}

// Each road junction has a landmark. Zero is the player's keep.
int Terrain::site(int x, int y) const
{
    int a = junction(x), b = junction(y);
    if (a == size / 2 && b == size / 2) return 0;
    if (a == size / 2 + spacing && b == size / 2) return 1;
    return 1 + hash(a, b) % 3;
}

const char *Terrain::place(int x, int y) const
{
    const char *names[] = {"Ashfall Keep", "Border outpost", "Woodland village", "Fallen fort"};
    if (SDL_abs(x - junction(x)) <= 12 && SDL_abs(y - junction(y)) <= 10) return names[site(x, y)];
    return "The wilds";
}

// Layouts are authored around clear entrances so roads always reach the beacon.
static int landmark(int type, int x, int y, unsigned n)
{
    int a = SDL_abs(x), b = SDL_abs(y);
    if (x == 0 && y == -2) return type == 0 ? LIT : BEACON;
    if (x == -3 && y == 0) return CHEST;
    if (x == 3 && y == -2) return type == 0 ? SMITH : CAPTIVE;
    if (x == -5 && y == -2 && (type == 0 || type == 2)) return HEALER;
    if (x == 4 && y == 2) return FIREPIT;
    if (x == -5 && y == 2 && type == 0) return CHEST;
    if (a == 2 && y == -4) return BANNER;
    if (a == 6 && y == -4) return FIREPIT;
    if (type == 2) {
        if (a == 5 && b == 3) return CHEST;
        if ((a == 7 && b >= 2) || (b == 5 && a >= 3) || (a == 3 && b >= 3)) return WALL;
        return EMPTY;
    }
    if (a == 8 || b == 5) {
        if (a < 2 || b < 1) return EMPTY;
        if (a == 8 && b == 5) return type == 0 && x * y > 0 ? RUBBLE : TOWER;
        if (type == 0 && y == 5 && x < -3 && x > -7) return RUBBLE;
        if (type == 1 && b == 5 && a < 6) return EMPTY;
        if ((y == -5 && x >= 3 && x <= 5) || (x == 8 && y == 2)) return RUBBLE;
        if (n % 8 == 0) return EMPTY;
        return n % 5 == 0 ? RUBBLE : WALL;
    }
    if (a > 5 && b > 1 && n % 5 == 1) return RUBBLE;
    return EMPTY;
}

Tile Terrain::generate(int x, int y) const
{
    int cx = junction(x), cy = junction(y);
    int dx = x - cx, dy = y - cy;
    unsigned n = hash(x, y);
    if (SDL_abs(dx) <= 8 && SDL_abs(dy) <= 5) {
        int type = site(x, y);
        int floor = type == 0 || type == 3 ? COURT : ROAD;
        if (type == 0 && ((dx < -2 && dy >= -3 && dy <= 3) || (dx > 2 && dy < 0))) floor = PLANK;
        if (type == 2 && SDL_abs(dx) > 2 && SDL_abs(dy) > 1) floor = PLANK;
        return {Uint8(floor), Uint8(landmark(type, dx, dy, n))};
    }
    // The bend goes to zero at each junction and across the castle gates.
    float bendX = sinf(dy * .07854f) * sinf(dy * .15708f) * 4;
    float bendY = sinf(dx * .07854f) * sinf(dx * .15708f) * 4;
    bendX *= SDL_clamp((SDL_abs(dy) - 9) * .12f, 0.f, 1.f);
    bendY *= SDL_clamp((SDL_abs(dx) - 9) * .12f, 0.f, 1.f);
    bool road = fabsf(dx - bendX) < 1.35f || fabsf(dy - bendY) < 1.35f;
    float height = .63f * noise(x, y, 31) + .26f * noise(x, y, 12) + .11f * noise(x, y, 5);
    float wet = noise(x + 713, y + 937, 22);
    // A stream west of the keep, with plank bridges where paths cross.
    float river = fabsf(x - size / 2 + 15 + 2.7f * sinf((y - size / 2) * .14f + seed % 8));
    bool near = SDL_abs(dx) < 12 && SDL_abs(dy) < 9;
    if (!near && (height < .28f || river < 2.1f)) return {Uint8(road ? PLANK : WATER), EMPTY};
    if (road) return {ROAD, EMPTY};
    int ground = (!near && (height < .34f || river < 3)) ? SAND
                 : wet > .56f                            ? PINEWOOD
                 : wet < .29f                            ? HEATH
                                                         : MEADOW;
    // Small, optional landmarks lie off the roads.
    int ruinX = 17 + hash(cx, cy + 9) % 13, ruinY = 16 + hash(cx + 8, cy) % 13;
    if (hash(cx + 1, cy) & 1) ruinX = -ruinX;
    if (hash(cx, cy + 1) & 1) ruinY = -ruinY;
    int rx = dx - ruinX, ry = dy - ruinY;
    if (SDL_abs(rx) <= 3 && SDL_abs(ry) <= 3) {
        if (rx == 0 && ry == 0) return {COURT, CHEST};
        if (rx == 2 && ry == 1) return {COURT, FIREPIT};
        if ((ry == -3 || rx == -3 || rx == 3) && n % 4)
            return {COURT, Uint8(n % 3 ? RUBBLE : WALL)};
        return {COURT, EMPTY};
    }
    int object = EMPTY;
    if (n % 100 < (ground == PINEWOOD ? 28 : ground == SAND ? 2 : 10))
        object = TREE;
    else if (n % 23 == 0)
        object = BOULDER;
    else if (n % 521 == 0)
        object = CHEST;
    if (SDL_abs(dx) <= 9 && SDL_abs(dy) <= 6) object = EMPTY;
    if (dx == 10 && dy == 2) object = BOULDER;
    if (dx == 10 && dy == -2) object = TREE;
    return {Uint8(ground), Uint8(object)};
}

// Direct-mapped cache. Edits survive eviction and are reapplied on regeneration.
Terrain::Chunk &Terrain::chunk(int x, int y)
{
    int a = x / 32, b = y / 32;
    Chunk &c = cache[b % 8][a % 8];
    if (c.x == a && c.y == b) return c;
    c.x = a;
    c.y = b;
    for (int j = 0; j < 32; j++)
        for (int i = 0; i < 32; i++)
            c.tiles[j][i] = generate(a * 32 + i, b * 32 + j);
    for (const Edit &e : edits)
        if (e.x / 32 == a && e.y / 32 == b) c.tiles[e.y % 32][e.x % 32] = e.tile;
    return c;
}
Tile Terrain::at(int x, int y)
{
    if (x < 0 || y < 0 || x >= size || y >= size) return {WATER, EMPTY};
    return chunk(x, y).tiles[y % 32][x % 32];
}
void Terrain::set(int x, int y, Tile tile)
{
    if (x < 0 || y < 0 || x >= size || y >= size) return;
    goalX = -1;
    chunk(x, y).tiles[y % 32][x % 32] = tile;
    for (Edit &e : edits)
        if (e.x == x && e.y == y) {
            e.tile = tile;
            return;
        }
    edits.push_back({x, y, tile});
}
bool Terrain::blocked(float x, float y, bool enemy)
{
    Tile t = at(int(floorf(x)), int(floorf(y)));
    if (t.ground == WATER) return true;
    if (t.object == GATE) return enemy;
    return t.object != EMPTY && t.object != RUBBLE && t.object != OPEN_CHEST;
}

int Terrain::underPlanks(int x, int y) const
{
    int ground = generate(x, y).ground;
    // Castle decking sits on stone. Bridges sit on water.
    if (ground == PLANK) {
        if (SDL_abs(x - junction(x)) <= 8 && SDL_abs(y - junction(y)) <= 5) return COURT;
        return WATER;
    }
    return ground;
}

void Terrain::routeTo(int x, int y)
{
    if (x == goalX && y == goalY) return;
    goalX = x;
    goalY = y;
    for (int &n : steps)
        n = -1;
    int queue[side * side];
    int begin = 0, end = 1;
    queue[0] = side * side / 2;
    steps[queue[0]] = 0;
    const int delta[] = {-1, 1, -side, side};
    while (begin < end) {
        int i = queue[begin++];
        int u = i % side, v = i / side;
        if (u == 0 || v == 0 || u == side - 1 || v == side - 1) continue;
        for (int d : delta) {
            int j = i + d;
            if (steps[j] >= 0) continue;
            if (blocked(x + j % side - side / 2 + .5f, y + j / side - side / 2 + .5f, true))
                continue;
            steps[j] = steps[i] + 1;
            queue[end++] = j;
        }
    }
}

// Return a neighboring index offset that leads closer to the player.
int Terrain::nextStep(int x, int y) const
{
    int u = x - goalX + side / 2, v = y - goalY + side / 2;
    if (u <= 0 || v <= 0 || u >= side - 1 || v >= side - 1) return 0;
    int i = v * side + u;
    const int delta[] = {-1, 1, -side, side};
    for (int d : delta)
        if (steps[i + d] >= 0 && steps[i + d] < steps[i])
            return d == side ? 2 : d == -side ? -2 : d;
    return 0;
}
