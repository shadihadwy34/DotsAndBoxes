#include <stdio.h>
#include "board.h"

void board_init(Board *b)
{
    for (int r = 0; r < DOT_ROWS; r++)
        for (int c = 0; c < BOX_COLS; c++)
            b->hline[r][c] = 0;

    for (int r = 0; r < BOX_ROWS; r++)
        for (int c = 0; c < DOT_COLS; c++)
            b->vline[r][c] = 0;

    for (int r = 0; r < BOX_ROWS; r++)
        for (int c = 0; c < BOX_COLS; c++)
            b->owner[r][c] = ' ';
}

void board_print_to(FILE *out, const Board *b)
{
    fprintf(out, "  ");
    for (int c = 0; c < DOT_COLS; c++)
        fprintf(out, "%d ", c);
    fprintf(out, "\n");

    for (int r = 0; r < DOT_ROWS; r++) {
        fprintf(out, "%d ", r);
        for (int c = 0; c < DOT_COLS; c++) {
            fprintf(out, ".");
            if (c < BOX_COLS)
                fprintf(out, "%c", b->hline[r][c] ? '-' : ' ');
        }
        fprintf(out, "\n");

        if (r < BOX_ROWS) {
            fprintf(out, "  ");
            for (int c = 0; c < DOT_COLS; c++) {
                fprintf(out, "%c", b->vline[r][c] ? '|' : ' ');
                if (c < BOX_COLS)
                    fprintf(out, "%c", b->owner[r][c]);
            }
            fprintf(out, "\n");
        }
    }
}

void board_print(const Board *b)
{
    board_print_to(stdout, b);
}

int board_line_taken(const Board *b, const Move *m)
{
    return (m->type == LINE_H) ? b->hline[m->r][m->c]
                               : b->vline[m->r][m->c];
}

void board_set_line(Board *b, const Move *m)
{
    if (m->type == LINE_H)
        b->hline[m->r][m->c] = 1;
    else
        b->vline[m->r][m->c] = 1;
}

int box_sides(const Board *b, int r, int c)
{
    return b->hline[r][c] + b->hline[r + 1][c] +
           b->vline[r][c] + b->vline[r][c + 1];
}
