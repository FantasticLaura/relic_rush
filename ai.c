/* ai.c - includes the different route-finding algorithms: BFS / Dijkstra / A* pathfinding*/
#include <limits.h>   /* INT_MAX */
#include <stdlib.h> 
#include "ai.h"
#include "game.h"

static int cell_id(int x, int y) { return y * MAP_W + x; }
static Position id_position(int id) { return (Position){id % MAP_W, id / MAP_W}; }
static int manhattan(Position a, Position b) {
    return abs(a.x - b.x) + abs(a.y - b.y);
}

/* Provided helper for weighted search: traps are passable, but costly.
   Normal cell = 1; trap = 10. This is a planning cost, not score loss. */
static int enter_cost(const Game *g, Position p) {
    return 1 + (g->trap[p.y][p.x] ? 9 : 0);
}

/* TODO P4: Complete the two small search sections below before you
   expect this function to return meaningful routes. This interface returns
   1 if a route exists and optionally writes its NEXT cell and total cost.
   Each open map cell is a node with up to four neighbours. */
int search_next_step(const Game *g, Position start, Position target,
                     SearchAlgorithm algorithm, Position *next, int *total_cost) {
    const Position dirs[4] = {{0, -1}, {-1, 0}, {1, 0}, {0, 1}};
    int distance[MAP_CELLS], parent[MAP_CELLS];
    unsigned char visited[MAP_CELLS] = {0};
    int queue[MAP_CELLS], front = 0, back = 0;
    int start_id, target_id;

    if (!game_walkable(g, start.x, start.y) ||
        !game_walkable(g, target.x, target.y)) return 0;
    start_id = cell_id(start.x, start.y);
    target_id = cell_id(target.x, target.y);
    for (int i = 0; i < MAP_CELLS; ++i) {
        distance[i] = INT_MAX / 4;
        parent[i] = -1;
    }
    distance[start_id] = 0;

    if (algorithm == SEARCH_BFS) {
        /* Queue-based unweighted shortest path. */
        queue[back++] = start_id;
        visited[start_id] = 1;
        while (front < back) {
            int current = queue[front++];
            Position p = id_position(current);
            if (current == target_id) break;
            for (int d = 0; d < 4; ++d) {
                int x = p.x + dirs[d].x;
                int y = p.y + dirs[d].y;
                if (!game_walkable(g, x, y)) continue;
                int n = cell_id(x, y);
                if (visited[n]) continue;
                /* TODO P4 - BFS (assessed):
                   Mark this neighbour as visited, set its distance,
                   remember its parent, and push it onto the queue.
                   Use visited[n], distance[n], parent[n], queue[back++].
                   The queue, neighbour loop, start and destination are
                   already set up for you above. */
                visited[n] = 1;
                distance[n] = distance[current] + 1;
                parent[n] = current;
                queue[back++] = n;            
            }
        }

    } else {
        /* Dijkstra (h=0) / A* (h=Manhattan) with a simple array-based
           priority selection. O(V^2) is fine for our small teaching grid. */
        for (int step = 0; step < MAP_CELLS; ++step) {
            int current = -1, best = INT_MAX;
            for (int i = 0; i < MAP_CELLS; ++i) {
                if (visited[i] || distance[i] >= INT_MAX / 4) continue;
                int h = algorithm == SEARCH_ASTAR ?
                        manhattan(id_position(i), target) : 0;
                int priority = distance[i] + h;
                if (priority < best) { best = priority; current = i; }
            }
            if (current < 0) break;
            if (current == target_id) break;
            visited[current] = 1;
            Position p = id_position(current);
            for (int d = 0; d < 4; ++d) {
                Position npos = {p.x + dirs[d].x, p.y + dirs[d].y};
                if (!game_walkable(g, npos.x, npos.y)) continue;
                int n = cell_id(npos.x, npos.y);
                int cost = distance[current] + enter_cost(g, npos);
                if (!visited[n] && cost < distance[n]) {
                    /* TODO P4 - WEIGHTED SEARCH (assessed):
                       Relax this edge by updating distance[n] and
                       parent[n] when a cheaper route has been found.
                       cost is already calculated using enter_cost().
                       The array-selection loop above supports Dijkstra
                       (h = 0) and A* (Manhattan heuristic). */
                       parent[n] = current;
                       distance[n] = cost;
                }
            }
        }
    }

    if (distance[target_id] >= INT_MAX / 4) return 0;
    if (total_cost) *total_cost = distance[target_id];
    if (start_id == target_id) {
        if (next) *next = start;
        return 1;
    }
    int current = target_id;
    while (parent[current] != start_id) {
        if (parent[current] < 0) return 0;
        current = parent[current];
    }
    if (next) *next = id_position(current);
    return 1;
}

static int BFS_unexplored_cell(Game *g, Position start, Position *target){
    const Position dirs[4] = {{0, -1}, {0, 1}, {1, 0}, {-1, 0}};
    unsigned char visited[MAP_CELLS] = {0};
    int queue[MAP_CELLS], front = 0, back = 0;
    int start_id;
    
    if (!game_walkable(g, start.x, start.y)) return 0;
    start_id = cell_id(start.x, start.y);
    
    queue[back++] = start_id;
    visited[start_id] = 1;
    while (front < back){
        int current = queue[front++];
        Position p = id_position(current);
        if (g->explored[p.y][p.x] == 0){
            *target = p;
            return 1;
        }
        for (int d = 0; d < 4; ++d) {
            int x = p.x + dirs[d].x;
            int y = p.y + dirs[d].y;
            if (!game_walkable(g, x, y)) continue;
            int n = cell_id(x, y);
            if (visited[n]) continue;
            visited[n] = 1;
            queue[back++] = n;            
        }
    }
    return 0;
}

void random_AI_movement(Game *g){ //chooses random movement in case it hasn't found anything
    int mov = rand() % (4) + 1;
    switch (mov){
    case 1: /*U*/
        game_set_heading(g, 1, 0, -1);
        break;
    case 2: /*R*/
        game_set_heading(g, 1, 1, 0);
        break;
    case 3: /*D*/
        game_set_heading(g, 1, 0, 1);
        break;
    case 4: /*L*/
        game_set_heading(g, 1, -1, 0);
        break;
    }
}

/* TODO P4: Human vs AI (BLUE only). Called at most once on a shared
   movement tick (same speed as RED). This project provides
   search_next_step() AFTER completing the BFS and weighted-search TODOs
   above. Both the search implementation and AI decision logic are assessed.

   Core behaviour (for the basic AI requirement):
     - if carrying a relic: choose BLUE's base as the goal
     - otherwise choose an active, reachable relic
     - use search_next_step() to find the next neighbouring tile
     - update heading and move at most ONE tile per shared tick

   Possible improvements (the AI need not be perfect):
     - with fog enabled, only target relics on explored cells;
       if none is known, explore a reachable unknown cell
     - re-plan when walls, other players or goals change
     - handle a blocked robot by trying a different valid heading.

   Important: the supplied pathfinding helper sees the true wall/trap map.
   Fog hides unknown relic locations from target selection, not the full map.
   Never claim this is fully unknown-map navigation. */
void game_ai_step(Game *g) {
    if (g->mode != MODE_VS_AI) return;
    /* TODO P4: implement one autonomous decision and movement. */
    
    Position start = g->robots[1].position;
    Position end;

    int lowest_cost = INT_MAX;
    Position best_next = start;
    
    /*Choose BLUE's goal depending on if it is carrying a relic*/
    if (g->robots[1].carrying){
        end = g->robots[1].base;
        search_next_step(g, start, end, g->algorithm, &best_next, &lowest_cost);
    }else{
        for (int relic_num = 0; relic_num < MAX_RELICS; ++relic_num){
            int relic_x = g->relics[relic_num].position.x;
            int relic_y = g->relics[relic_num].position.y;
            if ((g->fog_enabled && !(g->explored[relic_y][relic_x])) || (g->relics[relic_num].active == 0)) continue;
            int relic_cost = 1; //check placeholder value;
            Position next = start;
            if (!search_next_step(g, start, g->relics[relic_num].position, g->algorithm, &next, &relic_cost)) continue;
            if (relic_cost < lowest_cost){
                lowest_cost = relic_cost;
                best_next = next;
            }
        }
    }

    int x_AI = g->robots[1].position.x;
    int y_AI = g->robots[1].position.y;

    if (!(best_next.x == x_AI && best_next.y == y_AI)){
        int dx = best_next.x - g->robots[1].position.x;
        int dy = best_next.y - g->robots[1].position.y;
        game_set_heading(g, 1, dx, dy);
        if (g->robots[1].blocked) random_AI_movement(g);
        game_tick_player(g, 1);

    }else if (lowest_cost == INT_MAX && g->fog_enabled){
        Position target;
        if (BFS_unexplored_cell(g, start, &target)){
            if(search_next_step(g, start, target, g->algorithm, &best_next, &lowest_cost)){
                int dx = best_next.x - g->robots[1].position.x;
                int dy = best_next.y - g->robots[1].position.y;
                game_set_heading(g, 1, dx, dy);
                game_tick_player(g, 1);
            }
        }else{
            random_AI_movement(g);
            game_tick_player(g, 1);
        }
    }

    else{
        random_AI_movement(g);
        game_tick_player(g, 1);
    }
}