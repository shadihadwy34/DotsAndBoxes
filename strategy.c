#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "strategy.h"

#define MAX_MOVES (DOT_ROWS * BOX_COLS + BOX_ROWS * DOT_COLS)
#define SEARCH_LIMIT 20
#define UNKNOWN 127

static Move search_lines[MAX_MOVES];
static int search_count;
static signed char *memo;
static unsigned long states;

static int debug_enabled(void)
{
    const char *v = getenv("DB_DEBUG");
    return v != NULL && v[0] != '\0' && v[0] != '0';
}

static void print_line(const Move *m)
{
    if (m->type == LINE_H)
        fprintf(stderr, "%d %d %d %d", m->r, m->c, m->r, m->c + 1);
    else
        fprintf(stderr, "%d %d %d %d", m->r, m->c, m->r + 1, m->c);
}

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

static int box_has_sides(const Board *b, int r, int c, int sides)
{
    if (r < 0 || r >= BOX_ROWS || c < 0 || c >= BOX_COLS)
        return 0;
    return box_sides(b, r, c) == sides;
}

static int count_adjacent(const Board *b, const Move *m, int sides)
{
    if (m->type == LINE_H)
        return box_has_sides(b, m->r - 1, m->c, sides) +
               box_has_sides(b, m->r, m->c, sides);
    return box_has_sides(b, m->r, m->c - 1, sides) +
           box_has_sides(b, m->r, m->c, sides);
}

static void set_line(Board *b, const Move *m, int value)
{
    if (m->type == LINE_H)
        b->hline[m->r][m->c] = value;
    else
        b->vline[m->r][m->c] = value;
}

static int boxes_given_away(const Game *g, const Move *m)
{
    Game sim = *g;
    int given = 0;

    game_apply_move(&sim, m);

    for (;;) {
        Move list[MAX_MOVES];
        int n = list_moves(&sim.board, list);
        int taken = 0;

        for (int i = 0; i < n && !taken; i++)
            if (count_adjacent(&sim.board, &list[i], 3) > 0) {
                given += game_apply_move(&sim, &list[i]);
                taken = 1;
            }

        if (!taken)
            break;
    }

    return given;
}

static int solve(Board *b, unsigned mask)
{
    unsigned full = (1u << search_count) - 1u;

    if (mask == full)
        return 0;
    if (memo[mask] != UNKNOWN)
        return memo[mask];

    states++;

    int best = -100;

    for (int i = 0; i < search_count; i++) {
        unsigned bit = 1u << i;

        if (mask & bit)
            continue;

        int got = count_adjacent(b, &search_lines[i], 3);
        set_line(b, &search_lines[i], 1);
        int value = got > 0 ? got + solve(b, mask | bit)
                            : -solve(b, mask | bit);
        set_line(b, &search_lines[i], 0);

        if (value > best)
            best = value;
    }

    memo[mask] = (signed char)best;
    return best;
}

static Move endgame_move(const Game *g)
{
    Board b = g->board;
    int debug = debug_enabled();

    search_count = list_moves(&b, search_lines);

    size_t size = (size_t)1 << search_count;
    memo = malloc(size);
    if (memo == NULL)
        return search_lines[0];
    memset(memo, UNKNOWN, size);
    states = 0;

    if (debug)
        fprintf(stderr, "[bot] endgame search: %d undrawn lines, table of %lu states\n",
                search_count, (unsigned long)size);

    int best = -100;
    int best_index = 0;

    for (int i = 0; i < search_count; i++) {
        unsigned bit = 1u << i;

        int got = count_adjacent(&b, &search_lines[i], 3);
        set_line(&b, &search_lines[i], 1);
        int value = got > 0 ? got + solve(&b, bit) : -solve(&b, bit);
        set_line(&b, &search_lines[i], 0);

        if (debug) {
            fprintf(stderr, "[bot]   line ");
            print_line(&search_lines[i]);
            fprintf(stderr, "  boxes taken now: %d  value: %d\n", got, value);
        }

        if (value > best) {
            best = value;
            best_index = i;
        }
    }

    if (debug) {
        fprintf(stderr, "[bot] chosen line ");
        print_line(&search_lines[best_index]);
        fprintf(stderr, "  (value %d), states evaluated: %lu\n", best, states);
    }

    free(memo);
    memo = NULL;
    return search_lines[best_index];
}

Move strategy_choose_move(const Game *g)
{
    Move list[MAX_MOVES];
    Move safe[MAX_MOVES];
    int debug = debug_enabled();
    int n = list_moves(&g->board, list);

    if (n <= SEARCH_LIMIT)
        return endgame_move(g);

    for (int i = 0; i < n; i++) {
        if (count_adjacent(&g->board, &list[i], 3) > 0) {
            if (debug) {
                fprintf(stderr, "[bot] %d undrawn lines: completing a box with line ", n);
                print_line(&list[i]);
                fprintf(stderr, "\n");
            }
            return list[i];
        }
    }

    int safe_count = 0;
    for (int i = 0; i < n; i++)
        if (count_adjacent(&g->board, &list[i], 2) == 0)
            safe[safe_count++] = list[i];

    if (safe_count > 0) {
        static int seeded = 0;
        if (!seeded) {
            const char *seed = getenv("DB_SEED");
            srand(seed ? (unsigned)atoi(seed) : (unsigned)time(NULL));
            seeded = 1;
        }

        int pick = rand() % safe_count;
        if (debug) {
            fprintf(stderr, "[bot] %d undrawn lines, %d safe: random safe line ", n, safe_count);
            print_line(&safe[pick]);
            fprintf(stderr, "\n");
        }
        return safe[pick];
    }

    int best_index = 0;
    int best_given = 1000;

    for (int i = 0; i < n; i++) {
        int given = boxes_given_away(g, &list[i]);

        if (debug) {
            fprintf(stderr, "[bot]   sacrifice line ");
            print_line(&list[i]);
            fprintf(stderr, "  gives away %d box(es)\n", given);
        }

        if (given < best_given) {
            best_given = given;
            best_index = i;
        }
    }

    if (debug) {
        fprintf(stderr, "[bot] no safe line: sacrificing line ");
        print_line(&list[best_index]);
        fprintf(stderr, " (gives away %d)\n", best_given);
    }

    return list[best_index];
}