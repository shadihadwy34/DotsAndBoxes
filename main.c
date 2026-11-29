#include <stdio.h>
#include "board.h"
#include "input.h"
#include "game.h"
#include "bot.h"

static int choose_mode(void)
{
    char buf[64];

    for (;;) {
        printf("Select mode:\n  1) Two players\n  2) Play against the bot\nChoice: ");
        if (fgets(buf, sizeof buf, stdin) == NULL)
            return 0;
        if (buf[0] == '1' && buf[1] == '\n')
            return 1;
        if (buf[0] == '2' && buf[1] == '\n')
            return 2;
        printf("Invalid choice. Enter 1 or 2.\n");
    }
}

int main(void)
{
    Game g;
    Move m;
    int mode = choose_mode();

    if (mode == 0)
        return 0;

    game_init(&g);
    board_print(&g.board);

    while (!game_over(&g)) {
        if (mode == 2 && g.current == 'B') {
            m = bot_choose_move(&g);
            if (m.type == LINE_H)
                printf("Bot (B) plays: %d %d %d %d\n", m.r, m.c, m.r, m.c + 1);
            else
                printf("Bot (B) plays: %d %d %d %d\n", m.r, m.c, m.r + 1, m.c);
        } else {
            printf("Player %c's turn. Enter the row and column of the first dot "
                   "(e.g., A0 -> 0 0) and second dot: ", g.current);

            MoveStatus s = read_move(&g.board, &m);
            if (s == MOVE_EOF)
                return 0;
            if (s != MOVE_OK) {
                printf("%s\n", move_status_msg(s));
                continue;
            }
        }

        game_apply_move(&g, &m);
        game_print_scores(&g);
        board_print(&g.board);
    }

    game_print_result(&g);
    return 0;
}