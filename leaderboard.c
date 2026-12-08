/*
leaderboard.c 
Purpose: processes leaderboard, updates leaderboard txt and store this information*/

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "leaderboard.h"

/*compare scores, if they have the same value, it is resolved by alphabetical order.*/
static int score_compare(const void *a, const void *b) {
    const ScoreEntry *left = a;
    const ScoreEntry *right = b;
    if (left->score != right->score)
        return left->score < right->score ? 1 : -1;
    return strcmp(left->name, right->name);
}

/*Open leaderboard.txt file, loop through the entries and store the top 10 in the scores struct*/
int load_scores(ScoreEntry *scores, int capacity) {
    FILE *file = fopen("leaderboard.txt", "r");
    if (!file) return 0;
    char line[120];
    int count = 0;
    while (count < capacity && fgets(line, sizeof(line), file)) {
        ScoreEntry entry = {0};
        if (sscanf(line, "%d\t%19[^\t]\t%19[^\n]", &entry.score,
                   entry.name, entry.mode) == 3)
            scores[count++] = entry;
    }
    fclose(file);
    qsort(scores, (size_t)count, sizeof(scores[0]), score_compare);
    return count;
}

/* Update leaderboard.txt using file I/O.
   Store at most MAX_LEADERBOARD entries ordered by score (descending).
 */
int save_score(const char *name, int score, const char *mode) {

    
    ScoreEntry scores[MAX_LEADERBOARD + 1] = {0};
    int count = load_scores(scores, MAX_LEADERBOARD);

    //Create a new struct element to add in the scores struct
    ScoreEntry new_score = {0};
    new_score.score = score;
    strncpy(new_score.name, name, 19); //limits size in copied string
    strncpy(new_score.mode, mode, 19); // limits size in coppied string;
    
    scores[count++] = new_score;

    qsort(scores, (size_t)count, sizeof(scores[0]), score_compare);

    FILE *file = fopen("leaderboard.txt", "w");
    if (file == NULL) return 0; //failure
    
    for (int i = 0; i < count && i < MAX_LEADERBOARD; ++i){ //checks that the new entry index is less than 10 (max) and that less than the overal entries count, avoid empty lines
        fprintf(file, "%d\t%s\t%s\n", scores[i].score, scores[i].name, scores[i].mode);
    }

    fclose(file);

    return 1; //success
}
