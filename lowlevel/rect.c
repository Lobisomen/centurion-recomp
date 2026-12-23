/* In the original, these are in fill.asm. */
#include "../game/game.h"

/* 0:81a8 - Work out the common part of two rectangles; false if there is none. `common` may be NULL if only the
 * answer matters. */
int16_t rect_intersect(const Rect *a, const Rect *b, Rect *common)
{
    Rect spare;

    if (a == NULL || b == NULL)
        return FALSE;
    if (common == NULL)
        common = &spare;
    common->left = max(a->left, b->left);
    common->top = max(a->top, b->top);
    common->right = min(a->right, b->right);
    common->bottom = min(a->bottom, b->bottom);
    return common->bottom >= common->top && common->right >= common->left ? TRUE : FALSE;
}

/* 0:8216 - Smallest rectangle around two others. */
void rect_union(const Rect *a, const Rect *b, Rect *both)
{
    if (both == NULL)
        return;
    both->left = min(a->left, b->left);
    both->top = min(a->top, b->top);
    both->right = max(a->right, b->right);
    both->bottom = max(a->bottom, b->bottom);
}

/* 0:8264 - A missing rectangle contains nothing. */
int16_t rect_contains(int16_t x, int16_t y, const Rect *rect)
{
    return rect && x >= rect->left && x <= rect->right && y >= rect->top && y <= rect->bottom ? TRUE : FALSE;
}
