#include "Renderer.hpp"
#include <glad/glad.h>
#include <math.h>

// Each cell in the atlas holds one 16x16 sprite.
static Uint8 pixels[256][256][4];

static void dot(int id, int x, int y, unsigned color, int alpha = 255)
{
    Uint8 *p = pixels[id / 16 * 16 + y][id % 16 * 16 + x];
    p[0] = color >> 16;
    p[1] = color >> 8;
    p[2] = color;
    p[3] = alpha;
}

static void stamp(int id, const char *rows)
{
    const char *keys = "#saGwrRYctvPbdm";
    unsigned colors[] = {0x090618, 0x312442, 0x75658c, 0xcbb9ca, 0xfff0da,
                         0x95163b, 0xff344d, 0xffbf45, 0x66ffff, 0x198bbb,
                         0x6c2aa6, 0xdb75ff, 0x784137, 0x42396a, 0xff22ac};
    int x = 0, y = 0;
    for (int i = 0; rows[i]; i++) {
        if (rows[i] == '/') {
            x = 0;
            y++;
            continue;
        }
        const char *key = SDL_strchr(keys, rows[i]);
        if (key && x < 16 && y < 16) dot(id, x, y, colors[key - keys]);
        x++;
    }
}

void Renderer::makeAtlas()
{
    stamp(KNIGHT, "..#.........#../..#w#..##..#w#./..#Gw##GG##wG#./..#aGGGwGGGGa#./"
                  "...#aGGwGGaa#../...#sa#####s#../...#sa#cc#cG#../...#ss#####s#../"
                  "..##RRRRRRrr##./.#GG#rrrGa#GGG#/.#aa#ssaaG#aaa#/..##ss#YY#ss##./"
                  "...#aaG##aaa#../..#sss#..#sss#./..####....####.");
    stamp(BONES, ".....######/....#wwwwwG#/...#wwwwwwwG#/...#wGwwwGGG#/"
                 "...#G###G##a#/...#G#R#G#Ra#/....#GGG#Ga#/.....#wGwG#...#/"
                 "...#a#####G#.#G#/..#G#GwGwG#G##G#/..#a##a#as##a#a#/"
                 "...##G#G#G###Y#/....#Ga##G#..# /....#a#..#a#/...#GG#..#GG#");
    stamp(WING, "#.............#/#v#..#...#..#v#/#PP##v###v##PP#/.#PvsPPPPsvPv#/"
                ".#vs#YsssY#sv#./..#.#svvvs#.#../.....#G#G#...../......###");
    stamp(IMP, "#.............#/#G#..#####..#G#/#wG##RRRRR##Gw#/.#GGGrRRrGGGG#./"
               "..#rr#####rr#../.#RR#YY#YY#RR#./#rrR#rrrrr#Rrr#/#Rr##Gw#wG##rR#/"
               "#rs#arrrrra#sr#/#ss#saaYaas#ss#/.##r#######r##./..#rs#...#sr#../..####...####");
    stamp(MAGE, "......####/...#..#PPvv#../..#P##Pvssv#/.#mwm#v####s#/..#P#vs#mm#s#/"
                "...#.#s####v#/...b##vvvPvs#/...bGa#ss#sa# /...b##Pvvv#ss#/"
                "...b.#vPvsv#G#/...b#svPssvs#/...b#svPsssv# /...#ssvPsssvv#/..#ssvvsssvvss#");
    stamp(RIB, "..........###/......####wwG#../....##GwwwwGa#../...#wwGaGGas#../"
               "..#wGavvvvsG#../.#wGvPsvPvvGa#./.#GaPvPwwPvsG#./.#avvPwmmwPva#./"
               ".#avvPwmPwPva#./.#GaPvPwwPvsG#./.#wGvPsvPvvGa#./..#wGavvvvsG#../"
               "...#wwGaGGas#../....##GwwwwGa#../......####wwG#../..........###");
    stamp(WYRM, "..............##/...........###G#/......####GwGa#./....##wwwGGas#../"
                "..##wwwwwwwGG#../.#wwGGGGwGaaGa#./#wwGa###GGavPGa#/#Gaa#mwm#aPvwPG#/"
                "#aa#s###GwGavGa#/.#wGwGGGwaGGaa#./.#G#G#w#G#s#G#../..#.#.#.#.##aG#./"
                ".#a##...##Gaa#../..#GG###Gaa##.../...#aGGaa##...../....#####");
    stamp(TOMB, ".....#####/....#GGaaa#/...#Gaaaaas#/...#Gas#sas#/...#Gs###ss#/...#Gas#sas#/"
                "...#Gaaaaas#/...#aasssss#/...#sssssds#/..#aGaaaaasa#/..#sssssssss#/..##########");
    stamp(PILLAR, "..###########/.#aGGGGGGGGGa#/.#aasaaasaass# /..#sdssssdss#/...#aGaadas#/"
                  "...#aGaadas#/...#aaaadas#/...#aaasdas#/...#aasadas#/...#aasaads#/...#sssdsss#/"
                  "..#aGGGGGaaa#/..#aasaaasds#/.#aaasssssdss#/.############");
    stamp(FLAME,
          ".......R/......RY/.....RYR.R/....RRYYRY/....RYYwYYR/....RYwwwYR/.....RYwYR/......RRR");
    stamp(SHARD,
          ".......w/......cwc/......cwc/.....twwct/.....twwct/....tcwwwct/....tcwwwct/....twwwwct/"
          "....tcwwwct/....tcwwwct/.....twwct/.....twwct/......cwc/......cwc/.......w");
    stamp(SWORD, ".......w/......cwc/......cwc/......cwc/......cwc/......cwc/......cwc/......cwc/"
                 "......cwc/......cwc/...c..tct..c/....ccwwwcc/.......t/.......t/.......w");
    stamp(SPARK,
          ".......w/.......w/.......w/.......w/......www/......www/.....wwwww/"
          "wwwwwwwwwwwwwww/.....wwwww/......www/......www/.......w/.......w/.......w/.......w");

    for (int y = 0; y < 16; y++)
        for (int x = 0; x < 16; x++) {
            dot(WHITE, x, y, 0xffffff);
            float f = 1 - hypotf(x - 7.5f, y - 7.5f) / 8;
            if (f > 0) dot(GLOW, x, y, 0xffffff, int(f * f * 255));
            unsigned c = 0x282343;
            if (y == 0 || x == 0)
                c = 0x191633;
            else if (y == 1 || x == 1)
                c = 0x322d50;
            else if ((x * 7 + y * 19) % 23 == 0)
                c = 0x211d3c;
            dot(FLOOR, x, y, c);
        }

    glGenTextures(1, &atlas);
    glBindTexture(GL_TEXTURE_2D, atlas);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 256, 256, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
}
