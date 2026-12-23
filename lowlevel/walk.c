/* Lines and circles, point by point */
#include "../game/game.h"

/* 0:97c8 - Unlike draw_line, this stays inside of the clip area. */
void draw_pixel_line(int16_t x1, int16_t y1, int16_t x2, int16_t y2)
{
    line_walk(x1, y1, x2, y2, draw_pixel);
}

/* 0:97e2 - The same method as in draw_line, but with a function instead of a color, and in the direction of the
 * line. */
void line_walk(int16_t x1, int16_t y1, int16_t x2, int16_t y2, PointVisitor visit)
{
    int x = x1, y = y1, across = abs(x2 - x1), down = abs(y2 - y1);
    int step_x = x2 < x1 ? -1 : 1, step_y = y2 < y1 ? -1 : 1, error;

    if (across > down) {
        error = 2 * down - across;
        for (int left = across; left > 0; left--) {
            visit(x, y);
            x += step_x;
            if (error >= 0) {
                y += step_y;
                error -= 2 * across;
            }
            error += 2 * down;
        }
    } else {
        error = 2 * across - down;
        for (int left = down; left > 0; left--) {
            visit(x, y);
            y += step_y;
            if (error >= 0) {
                x += step_x;
                error -= 2 * down;
            }
            error += 2 * across;
        }
    }
    visit(x, y);
}

/* 0:996a - The points of all eighths that belong to one point of the first. They are visited from the last one to the
 * first. */
static void circle_eight_points(Point middle, int down, int across, PointVisitor visit)
{
    Point points[8];
    int count = 0;

    for (int half = 0; half < 2; half++) {
        points[count++] = (Point){ middle.x + down, middle.y + across };
        if (across != 0) {
            points[count++] = (Point){ middle.x + down, middle.y - across };
            if (down != 0) {
                points[count++] = (Point){ middle.x - down, middle.y - across };
                points[count++] = (Point){ middle.x - down, middle.y + across };
            }
        } else if (down != 0)
            points[count++] = (Point){ middle.x - down, middle.y };
        int other = down;
        down = across;
        across = other;
    }
    while (count-- > 0)
        visit(points[count].x, points[count].y);
}

/* 0:98e8, 0:9906 - A circle (Bresenham's method for one eighth, the rest by symmetry). Points on the diagonals are
 * visited twice. */
void circle_walk(int16_t x, int16_t y, int16_t radius, PointVisitor visit)
{
    Point middle = { x, y };
    int across = 0, down = radius, error = 3 - 2 * radius;

    do {
        circle_eight_points(middle, across, down, visit);
        if (error < 0)
            error += 5 + 4 * across;
        else
            error += 10 + 4 * (across - down--);
        across++;
    } while (across < down);
    if (across == down)
        circle_eight_points(middle, across, down, visit);
}
