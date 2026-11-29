#include "bot.h"

#define MAX_MOVES (DOT_ROWS * BOX_COLS + BOX_ROWS * DOT_COLS)

static int list_moves(const Board *b, Move *list)
{
    int n = 0;

    for (int r = 0; r < DOT_ROWS; r++)
        for (int c = 0; c < BOX_COLS; c++)
            if (!b->hline[r][c]) {
                list[n].type = LINE_H;
                list[n].r = r;
                list[n].c = c;
                n++;
            }

    for (int r = 0; r < BOX_ROWS; r++)
        for (int c = 0; c < DOT_COLS; c++)
            if (!b->vline[r][c]) {
                list[n].type = LINE_V;
                list[n].r = r;
                list[n].c = c;
                n++;
            }

    return n;
}

static int box_has_three(const Board *b, int r, int c)
{
    if (r < 0 || r >= BOX_ROWS || c < 0 || c >= BOX_COLS)
        return 0;
    return box_sides(b, r, c) == 3;
}

static int completes_box(const Board *b, const Move *m)
{
    if (m->type == LINE_H)
        return box_has_three(b, m->r - 1, m->c) || box_has_three(b, m->r, m->c);
    return box_has_three(b, m->r, m->c - 1) || box_has_three(b, m->r, m->c);
}

Move bot_choose_move(const Game *g)
{
    Move list[MAX_MOVES];
    int n = list_moves(&g->board, list);

    for (int i = 0; i < n; i++)
        if (completes_box(&g->board, &list[i]))
            return list[i];

    return list[0];
}