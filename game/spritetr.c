#include "game.h"

/* 4:bd3a - Draw the visible pictures of a list, and those that belong to each of them. Every time a
 * picture is drawn it moves on to its next frame. The delay should slow that down, but the original
 * compares the wrong way round: only a delay of 0 has an effect, and then the picture stands still
 * for 256 turns. The game has delays of 1 and 2. */
void sprite_tree_draw(SpriteNode *node, int16_t x, int16_t y)
{
    int16_t node_x, node_y;

    for (; node; node = node->next)
        if (node->visible) {
            node_x = node->x + node->frame_offsets[node->frame].x + x;
            node_y = node->y + node->frame_offsets[node->frame].y + y;
            sprite_draw(node->sprite + node->frame, node_x, node_y);
            node->frame_time++;
            if (node->frame_time <= node->frame_delay) {
                node->frame_time = 0;
                node->frame++;
                if (node->frame >= node->frame_count)
                    node->frame = 0;
            }
            if (node->child)
                sprite_tree_draw(node->child, node_x, node_y);
        }
}
