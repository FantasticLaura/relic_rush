/*
Header file for the set-up, movement, walls, robots, and relics
*/

#ifndef GAME_H
#define GAME_H

#include "types.h"

/*MAP SET-UP FUNCTION PROTOTYPES*/
/* Rules / world. No terminal code in this module, so it can be unit-tested. */
void game_init(Game *game, unsigned int seed, GameMode mode,
               SearchAlgorithm algorithm, int duration_seconds, int fog_enabled,
               const char *name_red, const char *name_blue);


/*MOVEMENT FUNCTION PROTOTYPES*/
/* Heading changes do not move the robot, the shared timer calls tick_player. */
int game_set_heading(Game *game, int player, int dx, int dy);

/*Moving player each tick*/
int game_tick_player(Game *game, int player);
/* Single-cell low-level move, also resolves automatic pickup and delivery. */
int game_move(Game *game, int player, int dx, int dy);
int game_tick_ms(const Game *game);

/*Moving walls function prototypes*/
int game_count_moving_walls(const Game *g);
int game_walls_set_heading(Game *g, int wall, int dx, int dy);
int game_walls_move(Game *g, int wall, int dx, int dy);
int game_tick_wall(Game *g, int wall);

/*Checks every open cell is still reachable*/
int game_connected(const Game *game);

/*One shared movement tick to update the game to show all the events that happened in that tick*/
void world_tick(Game *game, int tick_index);

/*MAP UNDERSTANDING, VERIFICATION AND CHANGES*/
/*Understanding map + verification*/
int game_count_walls(const Game *game);
int game_count_traps(const Game *game);
void game_reveal(Game *game);
int game_walkable(const Game *game, int x, int y);
int game_relic_at(const Game *game, int x, int y);
int game_active_player_count(const Game *game);
int game_count_relics(const Game *game);

#endif