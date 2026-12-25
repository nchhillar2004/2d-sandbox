#pragma once
#include <SDL3/SDL.h>
#include <vector>

// Coordinates are in tiles. A tile has a ground layer and one object.
enum Ground { MEADOW, PINEWOOD, HEATH, SAND, WATER, ROAD, COURT, PLANK, GROUND_COUNT };
enum Object {
    EMPTY,
    TREE,
    BOULDER,
    RUBBLE,
    WALL,
    GATE,
    TOWER,
    CHEST,
    OPEN_CHEST,
    BEACON,
    FIREPIT,
    BANNER,
    HEALER,
    SMITH,
    CAPTIVE,
    LIT,
    OBJECT_COUNT
};
struct Tile {
    Uint8 ground = MEADOW, object = EMPTY;
};
struct Edit {
    int x, y;
    Tile tile;
};

class Terrain
{
  public:
    static constexpr int spacing = 80;
    int size = 0, seed = 0;
    std::vector<Edit> edits;

    void start(int width, int worldSeed);
    unsigned hash(int x, int y) const;
    Tile at(int x, int y);
    int underPlanks(int x, int y) const;
    void routeTo(int x, int y);
    int nextStep(int x, int y) const;
    void set(int x, int y, Tile tile);
    bool blocked(float x, float y, bool enemy = false);
    int junction(int coordinate) const;
    int site(int x, int y) const;
    const char *place(int x, int y) const;

  private:
    struct Chunk {
        int x = -1, y = -1;
        Tile tiles[32][32];
    };
    Chunk cache[8][8];
    // One local breadth-first search serves all nearby monsters.
    static constexpr int side = 53;
    int goalX = -1, goalY = -1;
    int steps[side * side] = {};
    float noise(int x, int y, int scale) const;
    Tile generate(int x, int y) const;
    Chunk &chunk(int x, int y);
};
