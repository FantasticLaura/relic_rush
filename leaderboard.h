/*
leaderboard.h
Purpose: Header file for the leaderboard
*/

#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include "types.h"

int load_scores(ScoreEntry *scores, int capacity);
int save_score(const char *name, int score, const char *mode);

#endif