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

// Pixel sheets for the frontier. Lowercase letters are shaded tones.
static void frontier(int id, const char *pattern)
{
    const char *keys = "#dsBaAGWbtlYyrRfoOpPnNcCuv";
    const unsigned palette[] = {
        0x110f20, 0x272238, 0x40344e, 0x564761, 0x675879, 0x91829a, 0xc0afac, 0xffefce, 0x4d2930,
        0x88503c, 0xc67b49, 0xffc456, 0xb76028, 0x811b3e, 0xd43643, 0xff7250, 0x133134, 0x194644,
        0x216056, 0x30785c, 0x559555, 0x89b95d, 0x3bb8c8, 0x8bffff, 0x583986, 0xbd78ff};
    int x = 0, y = 0;
    for (int i = 0; pattern[i]; i++) {
        if (pattern[i] == '/') {
            x = 0;
            y++;
            continue;
        }
        const char *found = SDL_strchr(keys, pattern[i]);
        if (found && x < 16 && y < 16) dot(id, x, y, palette[found - keys]);
        x++;
    }
}

static void makeFrontier()
{
    frontier(
        OAK,
        "......###../....##nNn##/...#nNnPPnn##/..#NPnnPpnPpn#/.#nPpPpppppPP#/"
        ".#ppOnnPpOpoPp#/#PnPpOopopnppo#/#nPpOppOPpOooO#/.#OoOppoooOo##/"
        "..##oo#tooo#/....#bltbt##/.....#btlb#/......#tlb#/......#ltb#/.....#tlbtb#/....##bb#bb##");
    frontier(FIR, ".......# /......#n#/......#NP#/.....#nPp#/....#nPpOp#/.....#ONp#/....#nPppp#/"
                  "...#PNpOppO#/..#PpOOnpOo#/....#OnppO#/...#nPPppoO#/.#npPpOOoppoO#/"
                  "..##oo#tt#oo##/......#lb#/......#tb#/.....#ttb#");
    frontier(CRAG, ".......####/.....##GGAA##/...##GGAaAAA#/..#WGAaAAAsaa#/..#GAAAsaaass#/."
                   "#GAaAs#sssssd#/ .#Aasssdddddd#/..#######dd##");
    frontier(BRICK, "GGGGGGG#GGGGGGGG/AAAAAaa#AAAAAaaa/aaassaB#aaasssBB/BBBBBBB#BBBBBBBB/"
                    "ssssssssssssssss/#########d######/AAA#Aaaaaa#aAAAa/aaa#aaaass#aaaaa/"
                    "ass#ssssss#aaaBs/ddd#dddddd#ddddd/"
                    "aaaaaa#aaaaaaa#a/aaasss#asssssa#s/BBBBBs#sssBsss#s/ddd#dddddddd#ddd/"
                    "sss#ssssssss#sss/################");
    frontier(COFFER, "..############/.#YllYYYYllYY#/.#YttllllttYt#/.#YbbttttbbYb#/.#bbbbGAGbbbb#/."
                     "#YlllGYGlllYt#/.#Yttt#Y#tttYt#/.#YtttttttttYt#/.#YbbttttbbbYb#/"
                     ".#ybbbbbbbbbbyb#/..############");
    frontier(LOOTED,
             "..###########/.#YttllllttYt#/.#YbbbbbbbbYb#/.#Y########Yb#/.#############/."
             "#bbbbbbbbbbbb#/.#YtttGGGtttYt#/.#YbbbtttbbbYb#/.#ybbbbbbbbbyb#/..############");
    frontier(
        PENNANT,
        "......###/.....#GYG#/......#l#/..####GlG####/.#YYYYYYYYYYY#/.#rRRRRRRRRRr#/.#rRWRWRWRWRr#/"
        ".#rRRRWWWRRRRr#/.#rRRRRWRRRRr#/.#rRRRRWRRRRr#/.#rRRRRRRRRRr#/.#rrRRRrRRRrr#/"
        ".#r#rr#l#rr#r#/.##.##ltb##.##/......#t#/.....##b##");
    frontier(SENTRY, "......###/.....#GYG#/....#GA#AG#/...#GAAAaa#/.##AAAAAAaaa##/.#bbllbGbbllbb#/"
                     ".#YtbtbAbtbtYb#/"
                     ".#bbttbbbbttbb#/..#tYt#dd#tYt#/..#tlb#dd#tlb#/..#tbb#dd#tbb#/..#ttltbblttb#/"
                     "..#lttbbbbttb#/.#AAaassssaAAa#/.#ssddddddddss#/.##############");
    frontier(ARCH, "..############/.#GGGGGGGGGGA#/.#AAaAAaAAaAa#/.#sa########s#/.#GA#......#G#/"
                   ".#AA#......#A#/.#as#......#a#/.#GA#......#G#/"
                   ".#AA#......#A#/.#ss#......#s#/.#GA#......#G#/.#Aa#......#a#/.#ss#......#s#/"
                   "####........####");
    frontier(
        BOTTLE,
        "......###/......#l#/.....#GWG#/.....#WAG#/....#G..G#/...#GWRRRR#/...#GWRRRr#/...#GRRRRr#/"
        "....#rrrR#/.....####");
    frontier(
        BOW,
        "..#Y#/...#l##/....#tl##/....#..#ll#/.....#...#l#/.....#....#l#/......#....#l#/"
        "......#....#l#/"
        ".......#...#l#/.......#...#l#/........#..#l#/........#.#l#/.........#l#/.........#Y#");
    frontier(LOGS,
             ".....##....##/...##ll####Yl#/.##llttbt#Ylt#/#Ytbtbb#Yltt#/#lttbb#Yltt#/.###b#Yltt#/"
             "...#Yltbt#/...#Yltt#/....####");
    frontier(
        ALLY,
        ".....######/....#GWWGAA#/...#GGGYYGAA#/...#GAAYYAAA#/..#Gaasssssss#/..#aa#cc##cc#/"
        "...#s#cc##cc#/...#aaassssa#/..##ttttttt##/.#GA#lllYll#AG#/.#aa#OcoCco#aa#/.#ss#oOoooO#ss#/"
        "..##a##YY##a##/...#AAa##aAA#/...#bb#..#bb#/..####....####");
    frontier(AXE, "........####/.......#WWGA#/......#GGGAa#/.....#tGAAa#/....#lt#Aa#/...#lt#.##/"
                  "..#lt#/.#lt#/#lt#/.##");
}

void Renderer::makeAtlas()
{
    makeFrontier();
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
