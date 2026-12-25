#include "Renderer.hpp"
#include <glad/glad.h>

// Each number is one row of five bits. The last two rows allow descenders.
struct Glyph {
    char letter;
    Uint8 rows[9];
};
// clang-format off
static const Glyph glyphs[] = {
{'A',{14,17,17,31,17,17,17}}, {'B',{30,17,17,30,17,17,30}},
{'C',{15,16,16,16,16,16,15}}, {'D',{30,17,17,17,17,17,30}},
{'E',{31,16,16,30,16,16,31}}, {'F',{31,16,16,30,16,16,16}},
{'G',{15,16,16,23,17,17,15}}, {'H',{17,17,17,31,17,17,17}},
{'I',{14,4,4,4,4,4,14}}, {'J',{7,2,2,2,2,18,12}},
{'K',{17,18,20,24,20,18,17}}, {'L',{16,16,16,16,16,16,31}},
{'M',{17,27,21,21,17,17,17}}, {'N',{17,25,25,21,19,19,17}},
{'O',{14,17,17,17,17,17,14}}, {'P',{30,17,17,30,16,16,16}},
{'Q',{14,17,17,17,21,18,13}}, {'R',{30,17,17,30,20,18,17}},
{'S',{15,16,16,14,1,1,30}}, {'T',{31,4,4,4,4,4,4}},
{'U',{17,17,17,17,17,17,14}}, {'V',{17,17,17,17,17,10,4}},
{'W',{17,17,17,21,21,21,10}}, {'X',{17,17,10,4,10,17,17}},
{'Y',{17,17,10,4,4,4,4}}, {'Z',{31,1,2,4,8,16,31}},
{'a',{0,0,14,1,15,17,15}}, {'b',{16,16,30,17,17,17,30}},
{'c',{0,0,15,16,16,16,15}}, {'d',{1,1,15,17,17,17,15}},
{'e',{0,0,14,17,31,16,15}}, {'f',{3,4,4,15,4,4,4}},
{'g',{0,0,15,17,17,17,15,1,14}}, {'h',{16,16,30,17,17,17,17}},
{'i',{4,0,12,4,4,4,14}}, {'j',{2,0,6,2,2,2,2,2,12}},
{'k',{16,16,17,18,28,18,17}}, {'l',{12,4,4,4,4,4,2}},
{'m',{0,0,26,21,21,21,21}}, {'n',{0,0,30,17,17,17,17}},
{'o',{0,0,14,17,17,17,14}}, {'p',{0,0,30,17,17,17,30,16,16}},
{'q',{0,0,15,17,17,17,15,1,1}}, {'r',{0,0,23,24,16,16,16}},
{'s',{0,0,15,16,14,1,30}}, {'t',{4,4,15,4,4,4,3}},
{'u',{0,0,17,17,17,17,15}}, {'v',{0,0,17,17,17,10,4}},
{'w',{0,0,17,17,21,21,10}}, {'x',{0,0,17,10,4,10,17}},
{'y',{0,0,17,17,17,17,15,1,14}}, {'z',{0,0,31,2,4,8,31}},
{'0',{14,17,19,21,25,17,14}}, {'1',{4,12,4,4,4,4,14}},
{'2',{14,17,1,2,4,8,31}}, {'3',{30,1,1,14,1,1,30}},
{'4',{2,6,10,18,31,2,2}}, {'5',{31,16,16,30,1,1,30}},
{'6',{14,16,16,30,17,17,14}}, {'7',{31,1,2,4,8,8,8}},
{'8',{14,17,17,14,17,17,14}}, {'9',{14,17,17,15,1,1,14}},
{'!',{4,4,4,4,4,0,4}}, {'?',{14,17,1,2,4,0,4}}, {'.',{0,0,0,0,0,6,6}},
{',',{0,0,0,0,0,6,6,4,8}}, {'%',{25,25,2,4,8,19,19}}, {'/',{1,1,2,4,8,16,16}},
{'-',{0,0,0,15}}, {'+',{0,4,4,31,4,4}}, {':',{0,6,6,0,6,6}},
{'<',{1,2,4,8,4,2,1}}, {'>',{8,4,2,1,2,4,8}}, {'=',{0,0,31,0,31}},
{'(',{2,4,8,8,8,4,2}}, {')',{8,4,2,2,2,4,8}}, {39,{4,4,8}}
};
// clang-format on
static constexpr int cell = 64, fontSize = 60;
bool Renderer::makeFont()
{
    static Uint8 mask[1024][1024] = {};
    fontHeight = 46;
    advance[' '] = 23;
    for (const Glyph &g : glyphs) {
        int c = g.letter, left = 5, right = 0;
        for (int y = 0; y < 9; y++)
            for (int x = 0; x < 5; x++)
                if (g.rows[y] & (16 >> x)) {
                    left = SDL_min(left, x);
                    right = SDL_max(right, x);
                }
        advance[c] = (right - left + 2) * 6 + 2;
        // Slightly overweight strokes leave the counters open even at small sizes.
        for (int y = 0; y < 9; y++)
            for (int x = left; x <= right; x++) {
                if (!(g.rows[y] & (16 >> x))) continue;
                int top = (c / 16) * cell + 2 + 6 * y;
                int start = (c % 16) * cell + 2 + 6 * (x - left);
                for (int j = 0; j < 7; j++)
                    for (int i = 0; i < 8; i++)
                        mask[top + j][start + i] = 255;
            }
    }
    glGenTextures(1, &fontAtlas);
    glBindTexture(GL_TEXTURE_2D, fontAtlas);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 1024, 1024, 0, GL_RED, GL_UNSIGNED_BYTE, mask);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -0.32f);
    glGenerateMipmap(GL_TEXTURE_2D);
    return true;
}

static int printable(char c)
{
    return c >= 32 && c <= 126 ? c : '?';
}

float Renderer::measure(const char *str, float size)
{
    float width = 0;
    for (int i = 0; str[i]; i++)
        width += advance[printable(str[i])];
    return width * size / fontSize;
}

// All text coordinates refer to the vertical middle of the line.
void Renderer::text(float x, float y, const char *str, float size, unsigned color)
{
    float k = size / fontSize;
    for (int i = 0; str[i]; i++) {
        int c = printable(str[i]);
        if (c != ' ')
            image(FONT + c, x + (cell / 2 - 2) * k, y + (cell / 2 - 2 - fontHeight / 2) * k,
                  cell * k, color);
        x += advance[c] * k;
    }
}

void Renderer::center(float x, float y, const char *s, float size, unsigned color)
{
    text(x - measure(s, size) / 2, y, s, size, color);
}

void Renderer::right(float x, float y, const char *s, float size, unsigned color)
{
    text(x - measure(s, size), y, s, size, color);
}
