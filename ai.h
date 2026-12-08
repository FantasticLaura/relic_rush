/*
ai.h
Purpose: Header file for Autonomous Bot and Search Implementation
*/

#ifndef AI_H
#define AI_H

#include "types.h"

/*Tries to find the next step to take given an algorithm*/
int search_next_step(const Game *g, Position start, Position target,
                     SearchAlgorithm algorithm, Position *next, int *total_cost);

/*Random AI movement in case no next steps are found*/
void random_AI_movement(Game *g);

/*Applies one step movement per tick and handles unfound steps, also includes fog configuration*/
void game_ai_step(Game *g);

#endif
