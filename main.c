#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "board.h"
#include "input.h"
#include "game.h"
#include "bot.h"

static int choose_mode(void)
{
    char buf[64];

    for (;;) {
        printf("Select mode:\n"
               "  1) Two players (same console)\n"
               "  2) Play against the bot\n"
               "  3) Host a network game\n"
               "  4) Join a network game\n"
               "Choice: ");
        if (fgets(buf, sizeof buf, stdin) == NULL)
            return 0;
        if (buf[0] >= '1' && buf[0] <= '4' && buf[1] == '\n')
            return buf[0] - '0';
        printf("Invalid choice. Enter 1, 2, 3 or 4.\n");
    }
}

static int host_game(void)
{
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        return 1;
    }
    if (pid == 0) {
        if (freopen("/dev/null", "w", stdout) == NULL)
            _exit(1);
        execl("./dbserver", "dbserver", (char *)NULL);
        _exit(1);
    }

    sleep(1);
    execl("./dbclient", "dbclient", "127.0.0.1", (char *)NULL);
    perror("dbclient");
    return 1;
}

static int join_game(void)
{
    char ip[64];

    printf("Server IP address: ");
    fflush(stdout);
    if (fgets(ip, sizeof ip, stdin) == NULL)
        return 1;
    ip[strcspn(ip, "\r\n")] = '\0';

    execl("./dbclient", "dbclient", ip, (char *)NULL);
    perror("dbclient");
    return 1;
}

static int play_local(int mode)
{
    Game g;
    Move m;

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

int main(void)
{
    int mode = choose_mode();

    if (mode == 0)
        return 0;
    if (mode == 3)
        return host_game();
    if (mode == 4)
        return join_game();
    return play_local(mode);
}