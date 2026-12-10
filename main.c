#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <signal.h>

sig_atomic_t closeSignal = false;

void sleep_ms(int milliseconds) {
    if (milliseconds <= 0) return;

    struct timespec ts = {
        milliseconds / 1000,
        (milliseconds % 1000) * 1000000L
    };
    nanosleep(&ts, NULL);
}

int clamp(int val, int min, int max) {
    return (val < min) ? min : (val > max) ? max : val;
}

int clampMax(int val, int max) {
    return (val > max) ? max : val;
}

int clampMin(int val, int min) {
    return (val < min) ? min : val;
}

void render(int** gameArea, int nx, int ny) {
    printf("\033[2J\033[H");
    printf("\033[2J\033[H");

    for (int y = 0; y < ny; y++) {
        for (int x = 0; x < nx; x++) {
            printf("%s", gameArea[y][x] == 0 ? " \u2022 " : "");
            printf("%s", gameArea[y][x] == 1 ? " x " : "");
            printf("%s", gameArea[y][x] == 2 ? " o " : "");
        }
        printf("\n");
    }

    fflush(stdout);
}

int get_cell(int* const* gameArea, int nx, int ny, int x, int y, int fallback) {
    if (gameArea == NULL || gameArea[0] == NULL) return fallback;
    if (x < 0 || x >= nx || y < 0 || y >= ny)    return fallback;
    if (gameArea[y] == NULL)                     return fallback;

    return gameArea[y][x];
}

void game(int* const* buffer_A, int** buffer_B, int nx, int ny) {
    for(int y = 0; y < ny; y++) {
        for(int x = 0; x < nx; x++) {
            buffer_B[y][x] = 0;
        }
    }
    
    for(int y = 0; y < ny; y++) {
        for(int x = 0; x < nx; x++) {
            int t = get_cell(buffer_A, nx, ny, x, y-1, 0);
            int b = get_cell(buffer_A, nx, ny, x, y+1, 0);
            int l = get_cell(buffer_A, nx, ny, x-1, y, 0);
            int r = get_cell(buffer_A, nx, ny, x+1, y, 0);
            
            int tr = get_cell(buffer_A, nx, ny, x+1, y-1, 0);
            int tl = get_cell(buffer_A, nx, ny, x-1, y-1, 0);
            int br = get_cell(buffer_A, nx, ny, x+1, y+1, 0);
            int bl = get_cell(buffer_A, nx, ny, x-1, y+1, 0);

        
            int total = (tl > 0) + (t > 0) + (tr > 0)
                + (l  > 0)            + (r  > 0)
                + (bl > 0) + (b > 0)  + (br > 0);
            
            bool isDead = (buffer_A[y][x] == 0);

            if ((total == 2 && !isDead) || total == 3) {
                buffer_B[y][x] = 1;
             } else {
                buffer_B[y][x] = 0;
             }

        }
    }
}

static void exitfn(void) {
    closeSignal = true;
    fputs("\x1b[?1049l", stdout);
    fflush(stdout);
}

static void sigintfn(int) {
    closeSignal = true;
    fputs("\x1b[?1049l", stdout);
    fflush(stdout);
}

int main(void) {
    fputs("\x1b[?1049h", stdout);
    fflush(stdout);

    atexit(exitfn);
    signal(SIGINT, sigintfn);

    constexpr int GAME_SIZE_X = 50;
    constexpr int GAME_SIZE_Y = 30;

    const int MAX_X = GAME_SIZE_X - 1;
    const int MAX_Y = GAME_SIZE_Y - 1;
    const int MIN_X = 0;
    const int MIN_Y = 0;
    const int MIDPOINT_X = (GAME_SIZE_X / 2) < 0 ? 0 : ((GAME_SIZE_X / 2) > GAME_SIZE_X ? GAME_SIZE_X : (GAME_SIZE_X / 2));
    const int MIDPOINT_Y = (GAME_SIZE_Y / 2) < 0 ? 0 : ((GAME_SIZE_Y / 2) > GAME_SIZE_Y ? GAME_SIZE_Y : (GAME_SIZE_Y / 2));

    int** gameArea_A = calloc(GAME_SIZE_Y, sizeof(int*));
    for (int i = 0; i < GAME_SIZE_Y; i++) {
        gameArea_A[i] = calloc(GAME_SIZE_X, sizeof(int));
    }

    int** gameArea_B = calloc(GAME_SIZE_Y, sizeof(int*));
    for (int i = 0; i < GAME_SIZE_Y; i++) {
        gameArea_B[i] = calloc(GAME_SIZE_X, sizeof(int));
    }

    gameArea_A[clampMin(MIDPOINT_Y - 2, 0)][clampMin(MIDPOINT_X - 1, 0)] = 1;
    gameArea_A[clampMin(MIDPOINT_Y - 2, 0)][MIDPOINT_X] = 1;
    gameArea_A[clampMin(MIDPOINT_Y - 2, 0)][clampMax(MIDPOINT_X + 1, MAX_X)] = 1;

    gameArea_A[clampMin(MIDPOINT_Y - 1, 0)][clampMin(MIDPOINT_X - 2, 0)] = 1;
    gameArea_A[clampMin(MIDPOINT_Y - 1, 0)][clampMax(MIDPOINT_X + 2, MAX_X)] = 1;

    gameArea_A[MIDPOINT_Y][clampMin(MIDPOINT_X - 2, 0)] = 1;
    gameArea_A[MIDPOINT_Y][clampMax(MIDPOINT_X + 2, MAX_X)] = 1;

    gameArea_A[clampMax(MIDPOINT_Y + 1, MAX_Y)][clampMin(MIDPOINT_X - 2, 0)] = 1;
    gameArea_A[clampMax(MIDPOINT_Y + 1, MAX_Y)][clampMax(MIDPOINT_X + 2, MAX_X)] = 1;

    gameArea_A[clampMax(MIDPOINT_Y + 2, MAX_Y)][clampMin(MIDPOINT_X - 1, 0)] = 1;
    gameArea_A[clampMax(MIDPOINT_Y + 2, MAX_Y)][MIDPOINT_X] = 1;
    gameArea_A[clampMax(MIDPOINT_Y + 2, MAX_Y)][clampMax(MIDPOINT_X + 1, MAX_X)] = 1;

    int currentPingIndex = 0;

    int** cur = gameArea_A, **nxt = gameArea_B;

    render(cur, GAME_SIZE_X, GAME_SIZE_Y);
    while(!closeSignal) {
        game(cur, nxt, GAME_SIZE_X, GAME_SIZE_Y);
        render(nxt, GAME_SIZE_X, GAME_SIZE_Y);

        currentPingIndex = (currentPingIndex + 1) % 2;
        sleep_ms(1000);

        int** tmp = cur;
        cur = nxt;
        nxt = tmp;
    }

    for (int i = 0; i < GAME_SIZE_Y; i++) free(gameArea_A[i]);
    free(gameArea_A);

    for (int i = 0; i < GAME_SIZE_Y; i++) free(gameArea_B[i]);
    free(gameArea_B);

    return 0;
}