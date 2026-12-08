/*
game.c
Purpose: map set-up, enables movement, relics, levels, collisions, and moving walls
*/

#include <stdio.h>  
#include <string.h>
#include "game.h"
#include "ai.h" //world tick requires to know the AI's next step in case it is in that mode

/*RANDOM NUMBER GENERATION FOR SPAWNING RELICS, WALLS, AND RANDOM MOVEMENT*/
static unsigned int random_number(Game *g) {
    /* xorshift32: reproducible, no global RNG state. */
    unsigned int x = g->random_state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g->random_state = x;
    return x;
}

/*Generates a random number given the range it needs to lie in*/
static int random_range(Game *g, int min_value, int max_value) {
    return min_value + (int)(random_number(g) %
                            (unsigned)(max_value - min_value + 1));
}

/*CHECKING AND VERIFICATION*/
/*Checks if positions are equal*/
static int pos_equal(Position a, Position b) {
    return a.x == b.x && a.y == b.y;
}

/*Checks if the cell within the map*/
int game_walkable(const Game *g, int x, int y) {
    return x >= 0 && x < MAP_W && y >= 0 && y < MAP_H && !g->wall[y][x];
}

/*Checks if an active relic in that position*/
int game_relic_at(const Game *g, int x, int y) {
    for (int i = 0; i < MAX_RELICS; ++i) {
        if (g->relics[i].active &&
            g->relics[i].position.x == x && g->relics[i].position.y == y)
            return i;
    }
    return -1;
}

/*Checks if all open cells are reachable, including both bases*/
int game_connected(const Game *g) {
    unsigned char seen[MAP_H][MAP_W] = {{0}};
    Position queue[MAP_CELLS];
    int head = 0, tail = 0, open_cells = 0;
    const Position directions[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    Position start = g->robots[0].base;

    if (!game_walkable(g, start.x, start.y)) return 0;
    queue[tail++] = start;
    seen[start.y][start.x] = 1;
    for (int y = 0; y < MAP_H; ++y)
        for (int x = 0; x < MAP_W; ++x)
            open_cells += game_walkable(g, x, y);

    while (head < tail) {
        Position p = queue[head++];
        for (int d = 0; d < 4; ++d) {
            int x = p.x + directions[d].x;
            int y = p.y + directions[d].y;
            if (game_walkable(g, x, y) && !seen[y][x]) {
                seen[y][x] = 1;
                queue[tail++] = (Position){x, y};
            }
        }
    }
    return tail == open_cells;
}

/*Checks whether a cell is within 3 steps of a base*/
static int near_base(const Game *g, int x, int y) {
    for (int p = 0; p < 2; ++p) {
        Position b = g->robots[p].base;
        int distance = (x > b.x ? x - b.x : b.x - x) +
                       (y > b.y ? y - b.y : b.y - y);
        if (distance <= 3) return 1;
    }
    return 0;
}

/*UNDERSTANDING THE MAP*/
/*Count number of active relics*/
int game_count_relics(const Game *g) {
    int count = 0;
    for (int i = 0; i < MAX_RELICS; ++i) count += g->relics[i].active != 0;
    return count;
}

/*Count number of player*/
int game_active_player_count(const Game *g) {
    return (g->mode == MODE_SOLO) ? 1 : 2;
}

/*Count number of ruins/walls in the map*/
int game_count_walls(const Game *g) {
    int count = 0;
    for (int y = 0; y < MAP_H; ++y)
        for (int x = 0; x < MAP_W; ++x) count += (g->wall[y][x] != 0);
    return count;
}

/*Count number of traps in the map*/
int game_count_traps(const Game *g) {
    int count = 0;
    for (int y = 0; y < MAP_H; ++y)
        for (int x = 0; x < MAP_W; ++x) count += (g->trap[y][x] != 0);
    return count;
}

/*SPAWNING RUINS, TRAPS, AND RELICS*/
static void generate_ruins(Game *g, int target_wall_cells) {
    /* Random mirrored walls give both players equivalent starting terrain.
       Revert any placement that would disconnect the maze. */
    int placed = game_count_walls(g);
    for (int attempt = 0; attempt < 6000 && placed < target_wall_cells; ++attempt) {
        Position cells[12];
        int count = 0;
        int x = random_range(g, 2, MAP_W / 2 - 2);
        int y = random_range(g, 1, MAP_H - 2);
        /* Short mirrored segments, increasingly numerous each level. */
        int remaining_pairs = (target_wall_cells - placed) / 2;
        int len = random_range(g, 1, remaining_pairs < 3 ? remaining_pairs : 3);
        int horizontal = (int)(random_number(g) & 1u);
        int valid = 1;
        for (int i = 0; i < len; ++i) {
            int xx = x + (horizontal ? i : 0);
            int yy = y + (horizontal ? 0 : i);
            if (xx >= MAP_W / 2 || yy >= MAP_H - 1 ||
                near_base(g, xx, yy) || near_base(g, MAP_W - 1 - xx, yy) ||
                g->wall[yy][xx] || g->wall[yy][MAP_W - 1 - xx] ||
                g->trap[yy][xx] || g->trap[yy][MAP_W - 1 - xx] ||
                game_relic_at(g, xx, yy) >= 0 ||
                game_relic_at(g, MAP_W - 1 - xx, yy) >= 0) {
                valid = 0;
                break;
            }
            cells[count++] = (Position){xx, yy};
            cells[count++] = (Position){MAP_W - 1 - xx, yy};
        }
        if (!valid) continue;
        /* Never place new walls under either player, even during a level-up. */
        for (int i = 0; i < count; ++i)
            for (int p = 0; p < game_active_player_count(g); ++p)
                if (pos_equal(cells[i], g->robots[p].position)) valid = 0;
        if (!valid) continue;
        for (int i = 0; i < count; ++i)
            g->wall[cells[i].y][cells[i].x] = 1;
        if (!game_connected(g)) {
            for (int i = 0; i < count; ++i)
                g->wall[cells[i].y][cells[i].x] = 0;
        } else {
            placed += count;
        }
    }
}

/*Checks if a given cell is free so that a ruin/trap/relic can be set there*/
static int free_for_object(const Game *g, int x, int y) {
    if (!game_walkable(g, x, y) || g->trap[y][x] || near_base(g, x, y) ||
        game_relic_at(g, x, y) >= 0) return 0;
    for (int p = 0; p < game_active_player_count(g); ++p)
        if (g->robots[p].position.x == x && g->robots[p].position.y == y)
            return 0;
    return 1;
}

/*Finds an index in the array of structs of relics that is not active and therefore can be replaced by another one*/
static void spawn_relic(Game *g) {
    int slot = -1;
    for (int i = 0; i < MAX_RELICS; ++i) {
        if (!g->relics[i].active) {
            slot = i; //slot found
            break;
        }
    }
    
    if (slot == -1) return; /* no empty slot */

    static int flag_gold_value = 0;

    for (int attempt = 0; attempt < 1000; ++attempt) {
        int x = random_range(g, 1, MAP_W - 2);
        int y = random_range(g, 1, MAP_H - 2);
        if (!free_for_object(g, x, y)) continue;

         g->relics[slot].position.x = x;
         g->relics[slot].position.y = y;

         /*
         Generate a value from 0 - 100. 
         Use it for probabilities to assign values under the policy:
         if prob_value_relic < 80 -> 10, else 20. 0.8 probability for 10 and 0.2 for 20
         */
        if (!flag_gold_value){
            g->relics[slot].value = 20;
            flag_gold_value = 1;
        }

        int prob_value_relic = random_range(g, 0, 100);

        if (prob_value_relic <= 80){
           g->relics[slot].value = 10;
        }else{
           g->relics[slot].value = 20;
           flag_gold_value = 1;
        }

        g->relics[slot].active = 1;

         break;
    }
}

/*Generates traps and places them in a mirror pattern. Only places traps when there
is a different between those in the map and the corresonding num of traps for that layer
*/
static void spawn_traps(Game *g, int target_traps) {
    int placed = game_count_traps(g);
    for (int attempt = 0; attempt < 1000 && placed < target_traps; ++attempt) {
        int x = random_range(g, 2, MAP_W / 2 - 2);
        int y = random_range(g, 1, MAP_H - 2);
        int mx = MAP_W - 1 - x;
        if (!free_for_object(g, x, y) ||
            !free_for_object(g, mx, y)) continue;
        g->trap[y][x] = 1;
        g->trap[y][mx] = 1;
        placed += 2;
    }
}


/*MOVING WALLS IMPLEMENTATION*/
/*Count how many wallsa re moving*/
int game_count_moving_walls(const Game *g){
    return g->moving_wall_count;
}

/*Checks if there is a moving wall at a given cell*/
static int moving_wall_at(const Game *g, int x, int y){
    for (int i = 0; i < g->moving_wall_count; ++i){
        if (g->walls[i].moving == 1 &&
        g->walls[i].position.x == x && g->walls[i].position.y == y){
            return 1;
        }
    }
    return 0;
}

/*Set heading for the wall/ruin*/
int game_walls_set_heading(Game *g, int wall, int dx, int dy){
     //validates heading
    if (wall < 0 || wall >= game_count_moving_walls(g) ||
        (dx == 0 && dy == 0) || (dx != 0 && dy != 0) ||
        dx < -1 || dx > 1 || dy < -1 || dy > 1) return 0; //dx and dy represent the headings, if both are == 0 (No mov) if both != 0 (diagonal - not allowed)
    
    if (g->walls[wall].heading.x == dx && g->walls[wall].heading.y == dy){ //checks if new heading is the same as previous one
        return 0;
    }
    
    g->walls[wall].blocked = 0; //unblocks wall
    
    g->walls[wall].heading.x = dx;
    g->walls[wall].heading.y = dy;

    return 1;
}   

/*Randomly generates the heading of the wall*/
static void random_wall_heading(Game *g, int wall){
    int heading_ruin_random = random_range(g, 1, 4);
    /*switch to establish the heading of the wall*/
    switch (heading_ruin_random){
        case 1: /*U*/
            game_walls_set_heading(g, wall, 0, -1);
            break;
        case 2: /*R*/
            game_walls_set_heading(g, wall, 1, 0);
            break;
        case 3: /*D*/
            game_walls_set_heading(g, wall, 0, 1);
            break;
        case 4: /*L*/
            game_walls_set_heading(g, wall, -1, 0);
            break;
    }
}

/*Sets the headings and the walls that move*/
static void setting_walls_to_move(Game *g){

    if (g->level < 3) return; //only move when level is >= 3
    
    /*Count num of placed walls*/
    int available_ruins = game_count_walls(g);
    int target = (int)(available_ruins * (0.2 * (g->level)));

    for (int attempt = 0; attempt < 6000 && (g->moving_wall_count)< target; ++attempt){
        int candidate_x = random_range(g, 1, MAP_W - 2);
        int candidate_y = random_range(g, 1, MAP_H - 2);

        /*checks if there is a wall at a given cell and that it isn't moving*/
        if (g->wall[candidate_y][candidate_x] == 1 && !moving_wall_at(g, candidate_x, candidate_y)){
            
            /*adds new wall to moving walls*/
            int wall_id = g->moving_wall_count;

            g->walls[g->moving_wall_count].position.x = candidate_x;
            g->walls[g->moving_wall_count].position.y = candidate_y;
            g->walls[g->moving_wall_count].blocked = 0;
            g->walls[g->moving_wall_count].moving = 1;

            g->moving_wall_count++;

            random_wall_heading(g, wall_id);

        }
    }
}

/*Wall movement*/
int game_walls_move(Game *g, int wall, int dx, int dy){

    if (wall < 0 || wall >= game_count_moving_walls(g) || (g->walls[wall].moving == 0 ||
        (dx ==  0 && dy == 0) || (dx != 0 && dy != 0) ||
        dx < -1 || dx > 1 || dy < -1 || dy > 1)) return 0;

    Walls *w = &g->walls[wall];
    int target_x = w->position.x + dx;
    int target_y = w->position.y + dy;

    //check the different positions
    if (!free_for_object(g, target_x, target_y)){ //or g->wall[target_y][target_x] == 1;
        w->blocked = 1;
        return 0;
    }
    
    //only update pos if the path isn't blocked
    if (w->blocked == 0){
        g->wall[w->position.y][w->position.x] = 0;
        g->wall[target_y][target_x] = 1;

        if (!game_connected(g)){ /*checks if the new map is possible-connected*/
            g->wall[w->position.y][w->position.x] = 1;
            g->wall[target_y][target_x] = 0;
            w->blocked = 1;
            target_x = w->position.x;
            target_y = w->position.y;
        }

        w->position.x = target_x;
        w->position.y = target_y;
    }

    game_reveal(g);

    return 1;
}   

/*Action of a moving wall per tick*/
int game_tick_wall(Game *g, int wall){
    if (wall < 0 || wall >= game_count_moving_walls(g)) return 0;
    Walls *w = &g->walls[wall];
    if (w->blocked){
        random_wall_heading(g, wall); /*generate new heading*/
        w->blocked = 0; /*unblock wall so that it doesn't get stuck*/
    }

    int dx = w->heading.x;
    int dy = w->heading.y;

    return game_walls_move(g, wall, dx, dy);

}

/*SHOW MAP AFTER MOVEMENT*/
/* PROVIDED: fog reveals tiles at Manhattan distance <= 4 from either robot.
   Shared explored map; it remembers tiles previously seen. The search code
   still has access to the FULL wall/trap map, even while fog is enabled. */
void game_reveal(Game *g) {
    for (int p = 0; p < game_active_player_count(g); ++p) {
        Position robot = g->robots[p].position;
        for (int dy = -4; dy <= 4; ++dy) {
            for (int dx = -4; dx <= 4; ++dx) {
                int x = robot.x + dx;
                int y = robot.y + dy;
                if (x >= 0 && x < MAP_W && y >= 0 && y < MAP_H &&
                    (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy) <= 4)
                    g->explored[y][x] = 1;
            }
        }
    }
}

/*INITIALISE GAME*/
void game_init(Game *g, unsigned int seed, GameMode mode,
               SearchAlgorithm algorithm, int duration_seconds, int fog_enabled,
               const char *name_red, const char *name_blue) {
    memset(g, 0, sizeof(*g));
    g->seed = seed ? seed : 1u;
    g->random_state = g->seed;
    g->mode = mode;
    g->algorithm = algorithm;
    g->duration_seconds = duration_seconds;
    g->fog_enabled = fog_enabled;
    g->robots[0].base = (Position){3, MAP_H - 3};
    g->robots[1].base = (Position){MAP_W - 4, MAP_H - 3};
    for (int p = 0; p < 2; ++p) g->robots[p].position = g->robots[p].base;
    snprintf(g->robots[0].name, sizeof(g->robots[0].name), "%s",
             name_red && name_red[0] ? name_red : "RED");
    snprintf(g->robots[1].name, sizeof(g->robots[1].name), "%s",
             name_blue && name_blue[0] ? name_blue : "BLUE");
    g->level = 1;  
    g->robots[0].heading = (Position){1, 0};
    g->robots[1].heading = (Position){-1, 0};
    generate_ruins(g, 24);
    spawn_traps(g, 4);
    for (int i = 0; i < MAX_RELICS; ++i) spawn_relic(g);
    game_reveal(g);
    snprintf(g->message, sizeof(g->message),
             "Steer with WASD / IJKL. Pickup and home-base delivery are automatic!");
}

/*PLAYER MOVEMENT*/
/* Change direction without moving; changing to a DIFFERENT direction
   re-enables motion following a collision. Repeating the same direction does
   not clear a collision lock, so there can only be one penalty per impact. */
int game_set_heading(Game *g, int player, int dx, int dy) {
    //validates heading
    if (player < 0 || player >= game_active_player_count(g) ||
        (dx == 0 && dy == 0) || (dx != 0 && dy != 0) ||
        dx < -1 || dx > 1 || dy < -1 || dy > 1) return 0; //dx and dy represent the headings, if both are == 0 (No mov) if both != 0 (diagonal - not allowed)
    
        /* TODO P2: update g->robots[player].heading and blocked. */
        //Check if heading is the same. 
    if (g->robots[player].heading.x == dx && g->robots[player].heading.y == dy){
        return 0;
    }
    
    g->robots[player].blocked = 0; 

    g->robots[player].heading.x = dx;
    g->robots[player].heading.y = dy;

    return 1;
}

/*Setting of ticks and variation according to the level the game is on*/
int game_tick_ms(const Game *g) {
    static const int tick_ms[MAX_LEVEL] = {400, 340, 280, 230, 190};
    int level = g->level;
    if (level < 1) level = 1;
    if (level > MAX_LEVEL) level = MAX_LEVEL;
    return tick_ms[level - 1];
}

/*UPDATING THE LEVEL OF THE ROUND*/
static void update_level(Game *g) {
    (void)g;
    
    if (g->level < MAX_LEVEL){
        int count_deliveries = 0;
        for (int i = 0; i < game_active_player_count(g); ++i){ //count deliveries
            count_deliveries += (g->robots[i].deliveries);
        }
        int new_level = 1 + count_deliveries/DELIVERIES_PER_LEVEL;
        if (new_level > MAX_LEVEL) new_level = MAX_LEVEL;
        if (new_level > g->level){ //increase level
            (g->level)++;
            int count_ruins = 24 + 8*((g->level) - 1);
            generate_ruins(g, count_ruins); //add 8 extra ruins each level
            int count_traps = 4 + 4*((g->level) - 1); //add 4 traps each level
            spawn_traps(g, count_traps);
            setting_walls_to_move(g);
        }
    }
}

/* Automatically act when ENTERING a reward cell or the robot's own base.
   Pickup does not score; delivery increases score and may advance the level. */
static void resolve_cell(Game *g, int player) {
    (void)g;
    (void)player;

    int x_pos = g->robots[player].position.x;
    int y_pos = g->robots[player].position.y;


    //check if player is on a relic coordinate
    int idx_relic_in_pos = game_relic_at(g, x_pos, y_pos);
    if (idx_relic_in_pos != -1){
        if (!(g->robots[player].carrying)){ //for now only one relic at the time ?
            g->robots[player].carrying = g->relics[idx_relic_in_pos].value; 
            g->relics[idx_relic_in_pos].active = 0;
        }
    }

    //player returns to its home base and scores
    if (pos_equal(g->robots[player].base, g->robots[player].position) && g->robots[player].carrying > 0){
        g->robots[player].score += (g->robots[player].carrying);
        (g->robots[player].deliveries)++; 
        g->robots[player].carrying = 0;
        spawn_relic(g);
        update_level(g);
    } 

}
    
/* Move a robot ONE CELL in a cardinal direction.
   Suggested order: validate direction, check wall / opponent, apply a
   one-time penalty and mark blocked, or move; then handle traps, reveal
   the map and resolve pickup / delivery.
   - wall/boundary -2; other robot -1; entering a trap -4
   - do not move into walls or another robot
   - traversing traps is allowed; scores may be negative
   - game_tick_player() must prevent repeated impact penalties.
 */
int game_move(Game *g, int player, int dx, int dy) {
    if (player < 0 || player >= game_active_player_count(g) ||
        (dx == 0 && dy == 0) || (dx != 0 && dy != 0) ||
        dx < -1 || dx > 1 || dy < -1 || dy > 1) return 0;
    Robot *r = &g->robots[player];
    int target_x = r->position.x + dx;
    int target_y = r->position.y + dy;
    
    //check the different positions
    if (!game_walkable(g, target_x, target_y)){ //or g->wall[target_y][target_x] == 1;
        r->score -= 2;
        r->blocked = 1;
        return 0;
    }
    
    if(game_active_player_count(g) > 1){
        //accessing the other's robot's pos
        int other = 1 - player;
        Robot *r2 = &g->robots[other];
        if (r2->position.x == target_x && r2->position.y == target_y){
            r->score -= 1;
            r->blocked = 1;
            return 0;
        }
    }
    
    if (g->trap[target_y][target_x] == 1){
        r->score -= 4;
    } 
    
    //only update pos if the path isn't blocked
    if (game_walkable(g, target_x, target_y) && r->blocked == 0){
        r->position.x = target_x;
        r->position.y = target_y;
    }

    game_reveal(g);

    resolve_cell(g, player);

    return 0; //change??? to return 1
}

/* During each world tick, move in the CURRENT heading without
   requiring another key press; stop while blocked until a DIFFERENT
   heading is selected or the cell ahead is freed up by moving walls or moving player.
   Keep one movement opportunity per player per tick. */
int game_tick_player(Game *g, int player) {
    if (player < 0 || player >= game_active_player_count(g)) return 0;
    Robot *r = &g->robots[player];
    if (r->blocked){
        int next_x = r->position.x + r->heading.x;
        int next_y = r->position.y + r->heading.y;
        if (!game_walkable(g, next_x, next_y)) return 0; /*wall or trap is still ahead of the robot*/
        if (game_active_player_count(g) > 1){
            Robot *other = &g->robots[1-player];
            if (other->position.x == next_x && other->position.y == next_y){ /*robot is still ahead*/
                return 0;
            }
        }
        r->blocked = 0;
    }
    if (r->blocked) return 0;
    
    int dx = r->heading.x;
    int dy = r->heading.y;

    return game_move(g, player, dx, dy);

}



/*OVERALL TICK MOVEMENT*/
/* One shared movement tick. Alternate who moves first to avoid always
   favouring RED when two robots want the same relic/cell simultaneously. */
void world_tick(Game *game, int tick_index) {
    
    if (game->level >= 3 && tick_index % 3 == 0){ //only move walls from level 3 and every 3 ticks
        for (int i = 0; i < game_count_moving_walls(game); ++i){
            game_tick_wall(game, i);
        }
    }

    if (game->mode == MODE_SOLO) {
        game_tick_player(game, 0);
        return;
    }
    for (int n = 0; n < 2; ++n) {
        int p = ((tick_index & 1) + n) % 2;
        if (p == 1 && game->mode == MODE_VS_AI)
            game_ai_step(game);
        else
            game_tick_player(game, p);
    }
}