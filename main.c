#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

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

void render(int** gameArea, int n) {
    printf("\033[2J\033[H");

    for (int y = 0; y < n; y++) {
        for (int x = 0; x < n; x++) {
            printf("%s", gameArea[y][x] == 1 ? " X " : " . ");
        }
        printf("\n");
    }
}

void game(int** gameArea, int n, bool* somethingChanged) {
    for(int y = 0; y < n; y++) {
        for(int x = 0; x < n; x++) {
            int t = gameArea[clampMin(y-1, 0)][x];
            int b = gameArea[clampMax(y+1, n-1)][x];
            int l = gameArea[y][clampMin(x, 0)];
            int r = gameArea[y][clampMin(x, n-1)];
            
            int tl = gameArea[clampMin(y-1, 0)][clampMin(x, 0)];
            int tr = gameArea[clampMin(y-1, 0)][clampMin(x, n-1)];
            int bl = gameArea[clampMax(y+1, n-1)][clampMin(x, 0)];
            int br = gameArea[clampMax(y+1, n-1)][clampMin(x, n-1)];
            
            int total = (t == 1) + (b == 1)+ (r == 1)+ (l == 1)+ (tl == 1)+ (tr == 1)+ (bl == 1)+ (br == 1);

            bool isDead = (gameArea[y][x] == 0);
            // if(isDead) printf("Cell dead");

            if (isDead && total == 3) {
                gameArea[y][x] = 1;
                *somethingChanged = true;
                printf("Rebirth");
            }
            if(isDead) continue;

            if (total == 0) {
                gameArea[y][x] = 0;
                *somethingChanged = true;
                // printf("Cell alone");
            }
            if (total > 3) {
                gameArea[y][x] = 0;
                *somethingChanged = true;
                // printf("Cell overcrowded");
            }
        }
    }
}

int main(void) {
    constexpr int GAME_SIZE = 16;
    constexpr int MAX_X = GAME_SIZE - 1;
    constexpr int MAX_Y = GAME_SIZE - 1;
    constexpr int MIN_X = 0;
    constexpr int MIN_Y = 0;
    constexpr int MIDPOINT_X = (int)(GAME_SIZE / 2);
    constexpr int MIDPOINT_Y = (int)(GAME_SIZE / 2);

    int** gameArea = calloc(GAME_SIZE, sizeof(int*));
    for (int i = 0; i < GAME_SIZE; i++) {
        gameArea[i] = calloc(GAME_SIZE, sizeof(int));
    }
    gameArea[MIDPOINT_Y][MIDPOINT_X] = 1;
    gameArea[MIDPOINT_Y][clampMax(MIDPOINT_X + 1, MAX_X)] = 1;
    
    gameArea[MIDPOINT_Y - 8][MIDPOINT_X] = 1;
    gameArea[MIDPOINT_Y][clampMax(MIDPOINT_X + 20, MAX_X)] = 1;

    gameArea[MIDPOINT_Y + 5][MIDPOINT_X] = 1;
    gameArea[MIDPOINT_Y][clampMax(MIDPOINT_X + 30, MAX_X)] = 1;

    // const int updateRateS = 1;

    fflush(stdout);
    bool somethingChanged = true;
    while(1) {
        // printf("Update");
        game(gameArea, GAME_SIZE, &somethingChanged);
        sleep_ms(1000);

        if(!somethingChanged) continue;

        render(gameArea, GAME_SIZE);
        somethingChanged = false;

    }
}