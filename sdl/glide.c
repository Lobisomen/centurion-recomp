/* The units of a land battle and the ships while they glide: game/glide.c says where they are, and this draws them over the picture of the game. */
#include "pc.h"
#include "../game/game.h"

enum { MOST_TEXTURES = 512 };                   /* more than the pictures of a battle */

typedef struct {
    const uint8_t *pixels;                      /* of the sprite */
    SDL_Texture *texture;
} Known;

static Known known[MOST_TEXTURES];
static int known_count, known_battle;

void glide_forget(void)
{
    while (known_count)
        SDL_DestroyTexture(known[--known_count].texture);
}

static SDL_Texture *texture_of(SDL_Renderer *renderer, const Sprite *sprite)
{
    SDL_Texture *texture;
    uint32_t *pixels;
    int wide, high;

    for (int i = 0; i < known_count; i++)
        if (known[i].pixels == sprite->pixels)
            return known[i].texture;
    if (known_count == MOST_TEXTURES)
        glide_forget();
    pixels = monitor_sprite(sprite, &wide, &high);
    texture = pixels ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, wide, high) : NULL;
    if (texture) {
        SDL_UpdateTexture(texture, NULL, pixels, wide * (int)sizeof *pixels);
        SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_PIXELART);
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND_PREMULTIPLIED);
        known[known_count++] = (Known){ sprite->pixels, texture };
    }
    SDL_free(pixels);
    return texture;
}

bool glide_draw(SDL_Renderer *renderer, const SDL_FRect *seen, uint8_t shade)
{
    GlidePicture pictures[GLIDE_MOST];
    SDL_Rect inside = { (int)SDL_floorf(seen->x), (int)SDL_floorf(seen->y), (int)SDL_ceilf(seen->w), (int)SDL_ceilf(seen->h * (float)glide_rows() / SCREEN_ROWS - 0.5f) };
    float across = seen->w / SCREEN_COLUMNS, down = seen->h / SCREEN_ROWS;
    int count;

    if (!glide_is_on())
        return false;
    if (known_battle != glide_battle())
        glide_forget();
    known_battle = glide_battle();
    count = glide_pictures(pictures);
    SDL_SetRenderClipRect(renderer, &inside);
    for (int i = 0; i < count; i++) {
        const Sprite *sprite = pictures[i].sprite;
        SDL_Texture *texture = sprite && sprite->pixels ? texture_of(renderer, sprite) : NULL;

        if (texture) {
            SDL_FRect place = { seen->x + (pictures[i].x - (float)sprite->hotspot_x - 1) * across,
                                seen->y + (pictures[i].y - (float)sprite->hotspot_y - 1) * down,
                                (float)(sprite->width + 2) * across, (float)(sprite->height + 2) * down };

            SDL_SetTextureColorMod(texture, shade, shade, shade);
            SDL_RenderTexture(renderer, texture, NULL, &place);
        }
    }
    SDL_SetRenderClipRect(renderer, NULL);
    return true;
}
