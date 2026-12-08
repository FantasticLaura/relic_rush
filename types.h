/*
types.h
Purpose: Header file that includes all the constants + definitions required for the Relic Rush Game
*/

#ifndef TYPES_H
#define TYPES_H

#define MAP_W 43
#define MAP_H 16
#define MAP_CELLS (MAP_W * MAP_H)
#define MAX_RELICS 6
#define MAX_LEADERBOARD 10
#define DELIVERIES_PER_LEVEL 5
#define MAX_LEVEL 5


#define MIN_COLS 80
#define MIN_ROWS 30
#define BOARD_X 1
#define BOARD_Y 3
#define PANEL_X 48

#define CP_RED 1
#define CP_BLUE 2
#define CP_WALL 3
#define CP_RELIC 4
#define CP_GOLD 5
#define CP_TRAP 6
#define CP_BASE 7
#define CP_UNKNOWN 8

typedef struct { int x, y; } Position;

typedef enum { MODE_SOLO = 0, MODE_LOCAL = 1, MODE_VS_AI = 2 } GameMode;
typedef enum { SEARCH_BFS = 0, SEARCH_DIJKSTRA = 1, SEARCH_ASTAR = 2 } SearchAlgorithm;

typedef struct { //struct for information about +he relics
    Position position;
    int value;             /* 10 = standard, 20 = gold */
    int active;
} Relic;

typedef struct {
    Position position;
    Position base;
    Position heading;       /* Cardinal direction, moves automatically each tick. */
    int blocked;            /* A hit stops motion until heading changes. */
    int score;
    int carrying;          /* 0 when empty, otherwise treasure value */
    int deliveries;
    char name[20];
} Robot;

typedef struct{
    Position position;
    Position heading;
    int moving;
    int blocked;
} Walls;

typedef struct {
    unsigned int random_state;
    unsigned int seed;
    GameMode mode;
    SearchAlgorithm algorithm;
    int duration_seconds;
    int fog_enabled;
    int level;             /* Shared across both players and starts at 1. */
    unsigned char wall[MAP_H][MAP_W];
    unsigned char trap[MAP_H][MAP_W];
    unsigned char explored[MAP_H][MAP_W];
    Relic relics[MAX_RELICS];
    Robot robots[2];
    char message[128];
    Walls walls[MAP_CELLS];
    int moving_wall_count;
} Game;

typedef struct {
    int score;
    char name[20];
    char mode[20];
} ScoreEntry;

typedef struct {
    GameMode mode;
    SearchAlgorithm algorithm;
    int duration;
    int fog;
    char name_red[20];
    char name_blue[20];
} Options;

#endif
