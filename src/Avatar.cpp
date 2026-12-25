#include "Game.hpp"
#include <math.h>

// Three tones per dye, from shadow to highlight. Old save indexes stay valid.
struct Dye {
    unsigned dark, mid, light;
};
static const Dye hair[] = {{0x20172e, 0x443859, 0x796884}, {0x7a2731, 0xce5426, 0xffab55},
                           {0xa285b1, 0xe3cddd, 0xfff5e9}, {0xa35937, 0xf3b443, 0xffef8a},
                           {0x683878, 0xb060c0, 0xf9afff}, {0x532437, 0x884034, 0xc77647},
                           {0x135461, 0x26b3a6, 0x85ffe3}, {0x802d52, 0xea537d, 0xffafb2},
                           {0x244087, 0x4885e7, 0x8edcfe}, {0x611b36, 0xaf283a, 0xff5547}};
static const Dye skin[] = {{0xd68d84, 0xffd1b9, 0xffedda}, {0xcb735f, 0xf7ac74, 0xffd196},
                           {0xa84c49, 0xdd814e, 0xf9ac6a}, {0x77363f, 0xb15d3e, 0xe48a58},
                           {0x532639, 0x8a4235, 0xbc6545}, {0x371f30, 0x603136, 0x914932},
                           {0x1f5e57, 0x5eac7a, 0xa3dc8d}, {0x523d85, 0x9c7ccd, 0xd7b7f8}};
static const Dye outfits[] = {{0x212645, 0x495a98, 0xa4d7fe}, {0x193237, 0x307756, 0x95d472},
                              {0x491d34, 0xb63c3b, 0xff944c}, {0x2f174e, 0x7544ad, 0xc885fc},
                              {0x32273d, 0x564455, 0xa67f80}, {0x564965, 0xb8a9c3, 0xfff7dc}};
static const Dye scarves[] = {{0x770e30, 0xc91c35, 0xff4546}, {0x8c4015, 0xee8325, 0xffdc65},
                              {0x2442a0, 0x3689ed, 0x75dfff}, {0x117163, 0x23bea7, 0x99f9d1},
                              {0x4d2888, 0x9752e1, 0xdf99ff}, {0x956e8b, 0xe6c7ce, 0xfff6dd},
                              {0x151328, 0x39344f, 0x6c6686}};
static const unsigned eyes[] = {0x40d8ff, 0x3ecc82, 0xffaa24, 0xc06aff,
                                0x87402c, 0xd92036, 0xf4fdff, 0x332039};

// A single 32x32 frame. Each letter in the patterns refers to a palette entry.
// Adjacent pixels of the same color are drawn as one horizontal strip.
struct SpriteGrid {
    char data[32][32] = {};
    void put(int x, int y, const char *pattern)
    {
        int start = x;
        for (int i = 0; pattern[i]; i++) {
            char c = pattern[i];
            if (c == '/') {
                x = start;
                y++;
                continue;
            }
            if (c != '.' && c != ' ' && x >= 0 && x < 32 && y >= 0 && y < 32) data[y][x] = c;
            x++;
        }
    }
    void paint(Renderer &r, float left, float top, float p, const unsigned *palette,
               bool flip = false, float stride = 0)
    {
        for (int y = 0; y < 32; y++) {
            int x = 0;
            while (x < 32) {
                char c = data[y][x];
                int end = x + 1;
                while (end < 32 && data[y][end] == c)
                    end++;
                if (c) {
                    int column = flip ? 38 - end : x;
                    float lift = y >= 25 ? SDL_max(0.f, x < 19 ? stride : -stride) : 0;
                    r.rect(left + column * p, top + (y - lift) * p, (end - x) * p, p,
                           palette[(int)c]);
                }
                x = end;
            }
        }
    }
};

// Both tails follow the neck. The wave grows and arrives later toward the tips.
static void drawScarf(Renderer &r, float x, float y, float p, float time, const Dye &d, bool flip)
{
    for (int tail = 1; tail >= 0; tail--) {
        int length = tail ? 13 : 15;
        float wave[15], top[15], height[15];
        for (int i = 0; i < length; i++) {
            float u = float(i) / length;
            wave[i] = sinf(time * 4.6f - .52f * i + tail * .8f) + .35f * sinf(time * 7 - .8f * i);
            float offset = u * ((tail ? 5.3f : -2.f) + 1.85f * wave[i]);
            top[i] = y + (15 + offset) * p;
            height[i] = (i >= length - 2 ? 2 : 3) * p;
            r.rect(x + (flip ? 21 + i : 14 - i) * p, top[i] - p, 3 * p, height[i] + 2 * p,
                   0x100b1b);
        }
        for (int i = 0; i < length; i++) {
            float left = x + (flip ? 22 + i : 15 - i) * p;
            r.rect(left, top[i], p, height[i], d.mid);
            r.rect(left, top[i], p, p, wave[i] < .15f ? d.light : d.mid);
            r.rect(left, top[i] + height[i] - p, p, p, d.dark);
        }
    }
}

void Game::drawCharacter(float x, float y, float p, const Look &look)
{
    drawLook(x, y, p, look, -1);
}

void Game::drawLook(float x, float y, float p, const Look &look, int preview)
{
    const int *a = look.option;
    bool female = a[BODY] == 1;
    Dye h = hair[a[HAIR_COLOR]], s = skin[a[SKIN]], o = outfits[a[OUTFIT]], d = scarves[a[SCARF]];
    unsigned color[128] = {};
    color['#'] = 0x100b1b;
    color['h'] = h.dark;
    color['H'] = h.mid;
    color['W'] = h.light;
    color['s'] = s.dark;
    color['S'] = s.mid;
    color['F'] = s.light;
    color['a'] = o.dark;
    color['A'] = o.mid;
    color['L'] = o.light;
    color['r'] = d.dark;
    color['R'] = d.mid;
    color['T'] = d.light;
    color['e'] = eyes[a[EYES]];
    color['g'] = 0xffc55f;
    color['G'] = 0xffef9e;
    color['b'] = 0x492735;
    color['B'] = 0x834138;
    color['l'] = 0xbc6844;
    color['u'] = 0x5e4184;
    color['v'] = 0xb577e6;
    color['i'] = 0x9bdfea;

    float left = x - 19 * p, top = y - 16 * p;
    float idle = preview < 0 ? (.52f * sinf(clock_ * 2.75f) + .10f * sinf(clock_ * 5.5f)) : 0;
    bool running = preview == -1 && moving_ && (screen_ == HOME || screen_ == WORLD);
    bool flip = preview == -1 && (screen_ == HOME || screen_ == WORLD) && facingLeft_;
    float stride = running ? 1.9f * sinf(stepPhase_) : 0;
    float chest = top + p * (running ? -.42f * fabsf(stride) : idle);
    if (preview < 0) {
        if (running)
            drawScarf(draw_, left, chest, p, stepPhase_ * .18f, d, flip);
        else {
            // A resting scarf hangs behind the shoulder. No wave or idle offset.
            SpriteGrid cloth;
            cloth.put(6, 14,
                      ".......###/.....##TRr#/....#TRRr#/...#TRRr#/.##TRRrR#/.#TRRrRr#/.#TRr#Rr#/"
                      "#TRr##Rr#/#Rr#.#Rr#/#r#..#r#/##...##");
            cloth.paint(draw_, left, top, p, color, flip);
        }
    }
    SpriteGrid legs, body, head;
    legs.put(12, 22,
             "..###########/"
             "..#AAAaa#AAa#/"
             ".#ALAaa##aAAa#/"
             ".#LAAa#..#AAa#/"
             ".#Aaa#...#aAa#/"
             ".#lBB#...#lBB#/"
             ".#Bbb#...#bBB#/"
             "#lBBb#...#bBBl#/"
             "#BBbb#...#bbBB#/"
             "######...######");
    if (female) legs.put(14, 24, "SSa###..#aS/sa##....#as");
    body.put(11, 15,
             "...############/"
             "..#LAAaaAAAaaLa#/"
             ".#LAA#aAAAaa#AAa#/"
             ".#aaa#AAaAaA#aaa#/"
             ".#SFs#aAaAAa#sFS#/"
             ".#bBb#aaaaaa#bBb#/"
             "#ABba#bbBGgg#abbA#/"
             "#aaa#BBbBg#gB#aaa#/"
             "#sSF#aaaagggA#FSs#/"
             "#SSs#LAa##aAL#sSs#/"
             ".###..........###");
    if (female) {
        body.put(12, 16, ".#sS#aaAAAaa#Ss#/.#FF#AALaALA#Fs#");
        body.put(16, 18, "#LAAaAL#/ #AAaAa#/ #aaaaa#");
    }
    if (a[OUTFIT] == 0) body.put(12, 17, "#LLA#.......#AL#/#AaA#.......#aA#");
    if (a[OUTFIT] == 1) body.put(16, 17, ".....lB/....lB/...lB/..lB/.lB/Bb");
    if (a[OUTFIT] == 2) body.put(16, 17, "L....L/AL..LA/.AggA./..gg");
    if (a[OUTFIT] == 3)
        body.put(16, 18, ".L..L./..gg../..LL../....../....../....../L..#.L/AL.#.AL/LA#..#L");
    if (a[OUTFIT] == 5) body.put(16, 17, "gL..Lg/.LggL./..gL../..L...");
    // Equipment changes silhouette as well as cloth color.
    if (a[OUTFIT] == 1) {
        body.put(11, 16, ".#LLLA#/#LLAAa#/LAAaa##/Aa##/a#");
        body.put(14, 21, "#BBl#/#lgB#/#BBb#/.###");
    }
    if (a[OUTFIT] == 2) {
        body.put(10, 16, "..#gL#/.#gLLA#/ #LAAa#/#AAAa#/####/");
        body.put(23, 16, "#Lg#/ALgL#/aAAA#/aAA#/###");
    }
    if (a[OUTFIT] == 3) {
        body.put(11, 18, "#LAA#/#Aaa#/#aLA#/#aLA#");
        body.put(24, 18, "#AAL#/#aaA#/#ALa#/#ALa#");
    }
    if (a[OUTFIT] == 5) {
        body.put(11, 16, "..#gL#/.#GLAA#/ #gAAa#/.#####");
        body.put(24, 17, "#LGg#/#aAg#/####");
    }
    // Collar is worn over the armor.
    if (preview != OUTFIT)
        body.put(13, 14,
                 ".###########/"
                 "#TRRrrrrrrTR#/"
                 "#rRTRRRRRRRr#/"
                 ".###rrRTTr##/"
                 "....######");
    head.put(12, 4,
             "....#######/"
             "..##SSSSSSS##/"
             ".#sSSFFFFFFFs#/"
             ".#sSFFFFFFFFF#/"
             ".#sSFFFFFFFFF#/"
             ".#sSFFFFFFFFF#/"
             "#SSsSFFFFFFFF#/"
             "#sFsSFFFFFFFF#/"
             ".#ssSFFFFFFFF#/"
             "..##sSFFFFFFS#/"
             "....#sSSSSSS#/"
             ".....#######");
    // Hair, back to front. The high ponytail is tied behind the fringe.
    if (a[HAIR] == 5) {
        head.put(5, 0,
                 ".....#####/"
                 "...##WWWWW##/"
                 "..#WWWWHHWWW#/"
                 ".#WWHHHHHHWW#/"
                 "#WHHWWWHhhRRR#/"
                 "##HWWWhhhRr##/"
                 ".#HWWWhhh#/"
                 "#HHWWhhH#/"
                 "#HWhhhWH#/"
                 "##hh#WH#/"
                 ".##.#Hh#/"
                 "....#h#/"
                 ".....#");
    }
    if (a[HAIR] == 4 || a[HAIR] == 5) {
        head.put(8, 2,
                 ".....###....##/"
                 "......#WWW###W#/"
                 "....###HWWWWWWH#.##/"
                 ".###WWWHHHWWWWW###W#/"
                 "..#HHHWWWWHHWWWWWW#/"
                 "...#HHHWWWHWWWWHWW##/"
                 ".##HHHWWWHWWWWHWWHWW#/"
                 "#HHHHWWWHHWWW#HWH#HH#/"
                 ".#hhHHHhHHW##.HH#.##/"
                 "..#hhHh#hH#...h#..#/"
                 ".#hh##.#H#....#/"
                 ".##....#h#/"
                 "........#");
        if (a[HAIR] == 5) head.put(12, 7, "#HHHWW/.#hHWW/.#hHW#/.#HH#/.#HH#/.#hH#/.#hH#/.#h#/.##");
    } else if (a[HAIR] == 0) {
        head.put(11, 3,
                 "....########/...#HWWWWWWW##/..#WWWHHHHHWWW#/..#HHHHHHHHHHH#/..#hhHHhhhhhhh#/"
                 "..#hHH#..#h#../..#hh#...##/..#h#");
    } else if (a[HAIR] == 1) {
        head.put(10, 2,
                 "....###...###/...#WHH###WW#/.##HWWWWWWWWH##/#HHHHHHWHHWWWHH#/.#hHWWWHHWWHHWW##/"
                 ".#HHWWHHWHHHHWHH#/#hHWHHHWHHH#HHHH#/#hHHh#HHh#..#HH#/##hh##Hh#....#h#/"
                 "..#Hh###......##/..#h#");
    } else if (a[HAIR] == 2) {
        head.put(11, 2,
                 "......######/....##WWWWWW##/...#WWWHHHWWWW#/..#WWHHHHWHHHWW#/..#HHHHHWHHHHHH#/"
                 "..#HhHHWHH#HHHH#/.#HhhHHHh#.##HH#/ .#HhHHh##...#H#/ .#HhHH#.....#H#");
        for (int i = 0; i < 9; i++)
            head.put(11, 10 + i, "#hHH#..........#Hh#");
    }
    if (a[HAIR] == 4) {
        head.put(12, 11, "h#SS#/#sFs#/.#s#");
        head.put(16, 9, "HHW#/#WH#/#H#/#h#/.#");
    }
    // Keep the eyes readable under the longer fringe.
    head.put(17, 10, "###..###/.#eF.#eF/.#eF.#eF");
    if (female) head.put(16, 10, "####..###/.F#eF.#eF/.S#eF.#eF/g.SFFFFSS/.#SFFFFS#");
    if (preview < 0 && fmodf(clock_, 4.8f) > 4.66f) head.put(17, 10, "FFF..FFF/###..###/FFF..FFF");
    if (a[BEARD]) head.put(16, 13, "h#SFFFFSh/.hHHHHHh/.#hhHHh#/..#####");
    if (a[BEARD] == 2) head.put(17, 15, "hHHHHHh/#hHHHh#/.#hHh#/..###");
    if (a[HAT] == 1)
        head.put(12, 1,
                 ".#.....#.....#/ "
                 "#G#...#G#...#G#/#Gg#.#GgG#.#Gg#/#gGggggRggggGg#/#gggggRTrggggg#/.#############");
    if (a[HAT] == 2)
        head.put(8, 0,
                 ".........######/........#vvvuu#/.......#vvuu##/......#vvuuvu#/.....#vuuuuuvu#/"
                 "....#ggggGggggg#/..##uuuuuuuuuuuu##/##vvvvvvvvvvvvvvvv##/####################");
    if (a[HAT] == 3)
        head.put(9, 1,
                 "##................##/#G#..............#G#/#GG#............#GG#/"
                 ".#GG############GG#/.#gggLLLLLLLLLLggg#/..##AAAaaLLaaAAA##/....############");
    if (a[HAT] == 4) head.put(11, 6, ".###############/#TRRTRRRRRRggRRR#/#rrrrrrrrrrggrrr#");
    if (a[GLASSES] == 1)
        head.put(16, 9, ".ggg...ggg/g...g.g...g/g...ggg...g/g...g.g...g/.ggg...ggg");
    if (a[GLASSES] == 2) head.put(16, 10, "###########/#i###.##i##/.###...###");
    if (a[GLASSES] == 3) head.put(16, 10, ".ggg./g..ig/g.i.g/.ggg./g/g");
    if (preview < 0) legs.paint(draw_, left, top, p, color, flip, stride);
    if (preview < 0 || preview == OUTFIT) body.paint(draw_, left, chest, p, color, flip);
    if (preview != OUTFIT) head.paint(draw_, left, chest, p, color, flip);
}

unsigned Game::swatch(int part, int index)
{
    if (part == HAIR_COLOR) return hair[index].mid;
    if (part == SKIN) return skin[index].light;
    if (part == EYES) return eyes[index];
    if (part == SCARF) return scarves[index].mid;
    return 0;
}
