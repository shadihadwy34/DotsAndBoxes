#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include "game.h"
#include "input.h"

#define DEFAULT_PORT 5555
#define SEPARATOR "******************************************************************************"

typedef struct {
    char  symbol;
    int   fd;
    FILE *in;
    FILE *out;
} Player;

static Game game;
static Player players[2];
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t turn_changed = PTHREAD_COND_INITIALIZER;
static int finished = 0;

static void send_state(void)
{
    for (int i = 0; i < 2; i++) {
        fprintf(players[i].out, "%s\nPlayer A score: %d\nPlayer B score: %d\n%s\n",
                SEPARATOR, game.score_a, game.score_b, SEPARATOR);
        board_print_to(players[i].out, &game.board);
        fflush(players[i].out);
    }
}

static void result_text(char *buf, size_t size)
{
    const char *winner = game.score_a > game.score_b ? "Player A wins!"
                       : game.score_b > game.score_a ? "Player B wins!"
                       : "It's a tie!";

    snprintf(buf, size, "Game over!\nFinal score - Player A: %d, Player B: %d\n%s\n",
             game.score_a, game.score_b, winner);
}

static void finish_game(const char *text)
{
    if (finished)
        return;

    finished = 1;
    for (int i = 0; i < 2; i++) {
        fputs(text, players[i].out);
        fflush(players[i].out);
        shutdown(players[i].fd, SHUT_RDWR);
    }
    pthread_cond_broadcast(&turn_changed);
}

static void *player_thread(void *arg)
{
    Player *p = arg;
    char line[128];
    Move m;

    for (;;) {
        pthread_mutex_lock(&lock);
        while (!finished && game.current != p->symbol)
            pthread_cond_wait(&turn_changed, &lock);

        if (finished) {
            pthread_mutex_unlock(&lock);
            break;
        }

        fprintf(p->out, "Player %c, enter the row and column of the first dot and second dot: ",
                p->symbol);
        fflush(p->out);
        pthread_mutex_unlock(&lock);

        if (fgets(line, sizeof line, p->in) == NULL) {
            pthread_mutex_lock(&lock);
            finish_game("A player disconnected. Game over.\n");
            pthread_mutex_unlock(&lock);
            break;
        }

        pthread_mutex_lock(&lock);
        if (finished) {
            pthread_mutex_unlock(&lock);
            break;
        }

        MoveStatus s = parse_move(line, &game.board, &m);
        if (s != MOVE_OK) {
            fprintf(p->out, "%s\n", move_status_msg(s));
            fflush(p->out);
            pthread_mutex_unlock(&lock);
            continue;
        }

        game_apply_move(&game, &m);
        send_state();

        if (game_over(&game)) {
            char text[160];
            result_text(text, sizeof text);
            finish_game(text);
        }

        pthread_cond_broadcast(&turn_changed);
        pthread_mutex_unlock(&lock);
    }

    return NULL;
}

int main(int argc, char **argv)
{
    int port = (argc > 1) ? atoi(argv[1]) : DEFAULT_PORT;
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    struct sockaddr_in addr;
    pthread_t threads[2];

    signal(SIGPIPE, SIG_IGN);

    if (server_fd < 0) {
        perror("socket");
        return 1;
    }
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof opt);

    memset(&addr, 0, sizeof addr);
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((unsigned short)port);

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof addr) < 0) {
        perror("bind");
        return 1;
    }
    if (listen(server_fd, 2) < 0) {
        perror("listen");
        return 1;
    }

    printf("Waiting for 2 players on port %d...\n", port);

    for (int i = 0; i < 2; i++) {
        int fd = accept(server_fd, NULL, NULL);
        if (fd < 0) {
            perror("accept");
            return 1;
        }

        players[i].symbol = (i == 0) ? 'A' : 'B';
        players[i].fd = fd;
        players[i].in = fdopen(fd, "r");
        players[i].out = fdopen(dup(fd), "w");

        fprintf(players[i].out, "Connected as Player %c.\n", players[i].symbol);
        if (i == 0)
            fprintf(players[i].out, "Waiting for the second player...\n");
        fflush(players[i].out);
        printf("Player %c connected.\n", players[i].symbol);
    }
    close(server_fd);

    game_init(&game);

    pthread_mutex_lock(&lock);
    send_state();
    pthread_mutex_unlock(&lock);

    for (int i = 0; i < 2; i++)
        pthread_create(&threads[i], NULL, player_thread, &players[i]);
    for (int i = 0; i < 2; i++)
        pthread_join(threads[i], NULL);

    for (int i = 0; i < 2; i++) {
        fclose(players[i].in);
        fclose(players[i].out);
    }

    printf("Game finished.\n");
    return 0;
}
