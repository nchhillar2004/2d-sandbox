#include "Renderer.hpp"
#include <SDL3_ttf/SDL_ttf.h>
#include <glad/glad.h>

// Rasterize once. Text uses a filtered texture while sprites keep sharp pixels.
static constexpr int fontSize = 40;
static constexpr int cell = 64;

bool Renderer::makeFont()
{
    if (!TTF_Init()) return false;
    const char *paths[] = {"assets/ui.ttf",
                           "/usr/share/fonts/truetype/open-sans/OpenSans-Semibold.ttf",
                           "/usr/share/fonts/open-sans/OpenSans-SemiBold.ttf",
                           "/usr/share/fonts/google-noto-sans-vf-fonts/NotoSans[wght].ttf",
                           "/usr/share/fonts/google-noto-vf/NotoSans[wght].ttf",
                           "/usr/share/fonts/google-noto/NotoSans-Medium.ttf",
                           "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf",
                           "/usr/share/fonts/dejavu/DejaVuSans.ttf",
                           "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                           "C:/Windows/Fonts/seguisb.ttf",
                           "/System/Library/Fonts/Supplemental/Arial.ttf"};
    TTF_Font *font = nullptr;
    const char *custom = SDL_getenv("RIFTWATCH_FONT");
    if (custom) font = TTF_OpenFont(custom, fontSize);
    for (const char *path : paths) {
        if (font) break;
        font = TTF_OpenFont(path, fontSize);
    }
    if (!font) {
        TTF_Quit();
        return SDL_SetError("Set RIFTWATCH_FONT to a .ttf file or add assets/ui.ttf");
    }

    static Uint8 mask[1024][1024];
    SDL_memset(mask, 0, sizeof(mask));
    fontHeight = TTF_GetFontHeight(font);
    bool ok = true;
    for (int c = 32; c <= 126; c++) {
        char str[2] = {char(c), 0};
        SDL_Surface *surface = TTF_RenderText_Blended(font, str, 1, {255, 255, 255, 255});
        if (!surface) {
            ok = false;
            break;
        }
        advance[c] = surface->w;
        int x = (c % 16) * cell + 2, y = (c / 16) * cell + 2;
        for (int j = 0; j < surface->h && j < cell - 4; j++) {
            for (int i = 0; i < surface->w && i < cell - 4; i++) {
                Uint8 red, green, blue;
                SDL_ReadSurfacePixel(surface, i, j, &red, &green, &blue, &mask[y + j][x + i]);
            }
        }
        SDL_DestroySurface(surface);
    }
    TTF_CloseFont(font);
    TTF_Quit();
    if (!ok) return false;

    glGenTextures(1, &fontAtlas);
    glBindTexture(GL_TEXTURE_2D, fontAtlas);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 1024, 1024, 0, GL_RED, GL_UNSIGNED_BYTE, mask);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -0.45f);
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
