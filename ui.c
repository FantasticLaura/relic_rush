/*
ui.c
Purpose: ncurses interface: menu, name entry, drawing, keyboard input, game loop
*/

#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L   /* needed for clock_gettime() on Ubuntu */
#endif

#include <ctype.h>     
#include <ncurses.h>   
#include <stdio.h>     
#include <string.h>    
#include <time.h>      
#include "ui.h"
#include "game.h"         
#include "leaderboard.h"  

/*RETURN SEARCH ALGORITHM FROM ITS NUMERICAL IDENTIFIER*/
static const char *search_name(SearchAlgorithm algorithm) {
    switch (algorithm) {
        case SEARCH_BFS: return "BFS";
        case SEARCH_DIJKSTRA: return "Dijkstra";
        case SEARCH_ASTAR: return "A*";
    }
    return "Unknown";
}

/*RETURN MODE FROM ITS NUMERICAL IDENTIFIER*/
static const char *mode_name(GameMode mode) {
    if (mode == MODE_SOLO) return "Solo";
    if (mode == MODE_LOCAL) return "2 Players";
    return "Human vs AI";
}

/* PROVIDED: monotonic clock utility. Used for game ticks and round timer. */
static long long current_milliseconds(void) {
    struct timespec clock_value;
    clock_gettime(CLOCK_MONOTONIC, &clock_value);
    return (long long)clock_value.tv_sec * 1000 + clock_value.tv_nsec / 1000000;
}

/*Sets up colours*/
static void prepare_color(void) {
    if (!has_colors()) return;
    start_color();
    use_default_colors();
    init_pair(CP_RED, COLOR_RED, -1);
    init_pair(CP_BLUE, COLOR_CYAN, -1);
    init_pair(CP_WALL, COLOR_WHITE, -1);
    init_pair(CP_RELIC, COLOR_GREEN, -1);
    init_pair(CP_GOLD, COLOR_YELLOW, -1);
    init_pair(CP_TRAP, COLOR_MAGENTA, -1);
    init_pair(CP_BASE, COLOR_WHITE, -1);
    init_pair(CP_UNKNOWN, COLOR_BLUE, -1);
}

/*Turns on a given color pair*/
static void color_on(int pair) {
    if (has_colors()) attron(COLOR_PAIR(pair));
}

/*Turns off a given color pair*/
static void color_off(int pair) {
    if (has_colors()) attroff(COLOR_PAIR(pair));
}

/*Checks that the terminal is at least the minimum size*/
static int terminal_ready(void) { return COLS >= MIN_COLS && LINES >= MIN_ROWS; }

/*Outputs message when terminal is less than the minimum size*/
static void small_terminal_screen(void) {
    erase();
    mvprintw(1, 2, "RELIC RUSH needs at least %d columns x %d rows.",
             MIN_COLS, MIN_ROWS);
    mvprintw(3, 2, "Current terminal: %d x %d", COLS, LINES);
    mvprintw(5, 2, "Please enlarge your terminal window. Press Q to leave.");
    refresh();
}

/*Clears name*/
static void sanitize_name(char *str) {
    size_t len = strlen(str);
    for (size_t i = 0; i < len; ++i) {
        unsigned char c = (unsigned char)str[i];
        if (!(isalnum(c) || c == '-' || c == '_')) str[i] = '_';
    }
}

/* Ask for a player's name, validate/sanitize it and store it
   in `name` (max size-1 chars, null terminated). Enter may keep the default.
   `sanitize_name` above is a provided helper you may reuse. */
static void ask_name(char *name, size_t size, const char *prompt) {
    timeout(-1);
    curs_set(1);
    echo();

    addch('\n'); //keep row - same y value, but move x-coordinate (colums);
    int y = getcury(stdscr); //store y-pos of the curso to correctly place the test.

    attron(A_BOLD);
    mvaddstr(y, 6, prompt); 
    attroff(A_BOLD);
    mvprintw(y+1, 6, "Enter letters, digits, -, and _ only, (max %d). Press Enter keep default.", (int)size - 1);
    mvprintw(y+2, 6, "Name: ");
    char temp[size]; 
    getnstr(temp, size - 1);
    
    int has_text = 0; 
    for (int i = 0; temp[i] != '\0'; i++){
        if (!isspace((unsigned char)temp[i])) {has_text = 1; break;}
    }

    if (!(has_text)) temp[0] = '\0'; /*if it doesn't have characters that aren't spaces, make it an empty string*/

    sanitize_name(temp);

    if (strcmp(temp, "\0") != 0 && strcmp(temp, "") != 0 && strlen(temp) > 0){
        strcpy(name, temp); //only copy string when it is not the NULL character and it isn't empty and it is longer than 0
    }
    noecho();
    curs_set(0);
}

/*DRAW LEADERBOARD*/
static void draw_leaderboard(int x, int y, int max_rows) {
    ScoreEntry scores[MAX_LEADERBOARD] = {0};
    int count = load_scores(scores, MAX_LEADERBOARD);
    mvprintw(y, x, "TOP SCORES");
    if (count == 0) mvprintw(y + 1, x, "No scores yet");
    for (int i = 0; i < count && i < max_rows; ++i) {
        mvprintw(y + i + 1, x, "%2d. %-12.12s %5d",
                 i + 1, scores[i].name, scores[i].score);
    }
}


/*Draw rectangle*/
static void draw_rect(int y, int x, int h, int w){
    mvaddch(y, x, ACS_ULCORNER);
    mvhline(y, x + 1, ACS_HLINE, w - 2);
    mvaddch(y, x + w - 1, ACS_URCORNER); // x + w -1, because counting starts at x, therefore need w-1 extra spaces.
    mvvline(y + 1, x + w - 1, ACS_VLINE, h - 2);
    mvaddch(y + h - 1, x + w - 1, ACS_LRCORNER);
    mvhline(y + h - 1, x + 1, ACS_HLINE, w - 2);
    mvaddch(y + h - 1, x, ACS_LLCORNER);
    mvvline(y + 1, x, ACS_VLINE, h - 2);
}

/*DRAW MENU*/
static void draw_menu(const Options *options) {
    erase();
    if (!terminal_ready()) {
        small_terminal_screen();
        return;
    }

    color_on(CP_GOLD);
    mvhline(1, 5, '=', 72);
    int x_title = (72 - (int)strlen("RELIC RUSH: THE ANCIENT VAULT   [C / ncurses]"))/ 2 + 6;
    mvprintw(2, x_title, "RELIC RUSH: THE ANCIENT VAULT   [C / ncurses]");
    mvhline(3, 5, '=', 72);
    color_off(CP_GOLD);

    attron(A_BOLD);
    mvprintw(5, 6, "Explore a mystery vault, pick up relics, and deliver them!");
    attroff(A_BOLD);

    attrset(COLOR_PAIR(CP_RED));
    mvprintw(7, 8, "1   SOLO CHALLENGE");
    attroff(COLOR_PAIR(CP_RED));

    attrset(COLOR_PAIR(CP_BLUE));
    mvprintw(8, 8, "2   TWO PLAYERS (one keyboard)");
    attroff(COLOR_PAIR(CP_BLUE));

    attrset(COLOR_PAIR(CP_GOLD));
    mvprintw(9, 8, "3   HUMAN vs AI ROBOT");
    attroff(COLOR_PAIR(CP_GOLD));

    //left box
    draw_rect(11, 6, 5, 40);
    attron(A_BOLD);
    mvprintw(11, 8, "OPTIONS (press keys to change):");
    attroff(A_BOLD);
    mvprintw(12, 8, "A   AI pathfinding  : %-12s", search_name(options->algorithm));
    mvprintw(13, 8, "F   Mystery fog     : %s", options->fog ? "ON" : "OFF");
    mvprintw(14, 8, "T   Round duration  : %d seconds", options->duration);
   
    //right box
    draw_rect(11, 46, 5, 32);
    attron(A_BOLD);
    mvprintw(11, 48, " CONTROLS ");
    attroff(A_BOLD);
    color_on(CP_RED);
    mvprintw(12, 48, "Player 1:");
    color_off(CP_RED);
    mvprintw(12, 48 + strlen("Player 1: "), "W A S D");
    color_on(CP_BLUE);
    mvprintw(13, 48, "Player 2: ");
    color_off(CP_BLUE);
    mvprintw(13, 48 + strlen("Player 2: "), "I J K L/arrows");
    mvprintw(14, 48, "Keys steer; robots auto-move");

    //left bottom box
    draw_rect(16, 6, 7, 40);
    attron(A_BOLD);
    mvprintw(16, 8, "Rules: ");
    attroff(A_BOLD);
    mvprintw(17, 8, "Pass over relic to pick up");
    mvprintw(18, 8, "Pass over YOUR base to score");
    mvprintw(19, 8, "Can only carry one relic at a time");
    mvprintw(20, 8, "Can pass through traps");
    mvprintw(21, 8, "Can't pass through ruins or robots");
    
    //right bottom box
    draw_rect(16, 46, 7, 32);
    attron(A_BOLD);
    mvprintw(16, 48, "Configuration Keys:");
    attroff(A_BOLD);
    mvprintw(17, 48, "P   = pause, F = toggle fog");
    mvprintw(18, 48, "A   = change AI, H = help");
    mvprintw(19, 48, "T   = change time duration");
    mvprintw(20, 48, "+/- = adjust time by 10");
    mvprintw(21, 48, "Q   = quit round");

    attron(A_BOLD | A_ITALIC);
    mvprintw(23, 6, "Press 1, 2 or 3 to play. Press Q here to exit.");
    attroff(A_BOLD | A_ITALIC);

    refresh();
}

/*Assign game mode and processes keys in the menu screen*/
static int pick_mode(Options *options) {
    timeout(100);
    for (;;) {
        draw_menu(options);
        int key = getch();
        if (key == KEY_RESIZE) continue;
        if (key == ERR) continue;
        if (key >= 0 && key < 256) key = tolower((unsigned char)key);
        if (key == 'q') return 0;
        if (key == '1') {             //assigning solo mode
            options->mode = MODE_SOLO;
            return 1;
        }
        if (key == '2') {
            options->mode = MODE_LOCAL; //assigning two player mode
            return 1;
        }
        if (key == '3'){
            options->mode = MODE_VS_AI; 
            return 1;
        }

        if (key == 'a') {
            options->algorithm = (SearchAlgorithm)((options->algorithm + 1) % 3);
        } else if (key == 'f') {
            options->fog = !options->fog;
        } else if (key == 't') {
            options->duration = options->duration == 90 ? 120 :
                                options->duration == 120 ? 180 : 90;
        } else if (key == '+'){
            if (options->duration < 300) options->duration += 10;
        } else if (key == '-'){
            if (options->duration > 30) options->duration -= 10;
        }
    }
}

static void render_game(const Game *g, int seconds_left, int paused, int show_help) {
    erase();
    if (!terminal_ready()) { small_terminal_screen(); return; }
    color_on(CP_GOLD);
    mvprintw(0, 1, "RELIC RUSH: THE ANCIENT VAULT");
    color_off(CP_GOLD);
    mvprintw(1, 1, "%-11.11s | %3ds | Level %d/%d | %3dms/tick | %s",
             mode_name(g->mode), seconds_left, g->level, MAX_LEVEL,
             game_tick_ms(g), g->fog_enabled ? "FOG ON" : "FOG OFF");

    /* Board outline. */
    mvaddch(BOARD_Y - 1, BOARD_X - 1, '+');
    mvhline(BOARD_Y - 1, BOARD_X, '-', MAP_W);
    mvaddch(BOARD_Y - 1, BOARD_X + MAP_W, '+');
    for (int y = 0; y < MAP_H; ++y) {
        mvaddch(BOARD_Y + y, BOARD_X - 1, '|');
        mvaddch(BOARD_Y + y, BOARD_X + MAP_W, '|');
        for (int x = 0; x < MAP_W; ++x) {
            int col = CP_BASE;
            char character = ' ';
            if (g->fog_enabled && !g->explored[y][x]) {
                character = '?';
                col = CP_UNKNOWN;
            } else if (g->wall[y][x]) {
                character = '#';
                col = CP_WALL;
            } else if (g->trap[y][x]) {
                character = '^';
                col = CP_TRAP;
            } else {
                int relic = game_relic_at(g, x, y);
                if (relic >= 0) {
                    character = g->relics[relic].value == 20 ? '$' : '*';
                    col = g->relics[relic].value == 20 ? CP_GOLD : CP_RELIC;
                }
            }
            if (x == g->robots[0].base.x && y == g->robots[0].base.y) {
                character = 'R'; col = CP_RED;
            }
            if (g->mode != MODE_SOLO && x == g->robots[1].base.x &&
                y == g->robots[1].base.y) {
                character = 'B'; col = CP_BLUE;
            }
            for (int p = 0; p < game_active_player_count(g); ++p) {
                if (g->robots[p].position.x == x && g->robots[p].position.y == y) {
                    /* Character assigned to robot given its heading*/
                    col = p == 0 ? CP_RED : CP_BLUE; //assigns colour according to which player is it
                    if (g->robots[p].heading.x == 1){
                        character = '>';
                    }else if (g->robots[p].heading.x == -1){
                        character = '<';
                    }else if (g->robots[p].heading.y == 1){
                        character = 'v';
                    }else{
                        character = '^';
                    }
                }
            }
            color_on(col);
            mvaddch(BOARD_Y + y, BOARD_X + x, character);
            color_off(col);
        }
    }
    mvaddch(BOARD_Y + MAP_H, BOARD_X - 1, '+');
    mvhline(BOARD_Y + MAP_H, BOARD_X, '-', MAP_W);
    mvaddch(BOARD_Y + MAP_H, BOARD_X + MAP_W, '+');

    /*Show scoreboard including: name, current score,
       deliveries and carried relic value for each active player.
       In Human vs AI mode it also shows the search algorithm. */
    mvprintw(3, PANEL_X, "SCOREBOARD");

    //Player 1 Text
    attrset(COLOR_PAIR(CP_RED));
    attron(A_BOLD);
    mvprintw(5, PANEL_X, "Player 1: %s", g->robots[0].name);
    attroff(A_BOLD);
    attroff(COLOR_PAIR(CP_RED));
    mvprintw(6, PANEL_X, "%-12s %-4d", "Score", g->robots[0].score);
    mvprintw(7, PANEL_X, "%-12s %-4d", "Deliveries", g->robots[0].deliveries);
    mvprintw(8, PANEL_X, "%-12s %-4d", "Carrying", g->robots[0].carrying);

    if (g->mode !=  MODE_SOLO){
        //Player 2 Text
        attrset(COLOR_PAIR(CP_BLUE));
        attron(A_BOLD);
        if (g->mode == MODE_VS_AI) mvprintw(10, PANEL_X, "Player 2: AI");
        else mvprintw(10, PANEL_X, "Player 2: %s", g->robots[1].name);
        attroff(A_BOLD);
        attroff(COLOR_PAIR(CP_BLUE));
        mvprintw(11, PANEL_X, "%-12s %-4d", "Score", g->robots[1].score);
        mvprintw(12, PANEL_X, "%-12s %-4d", "Deliveries", g->robots[1].deliveries);
        mvprintw(13, PANEL_X, "%-12s %-4d", "Carrying", g->robots[1].carrying);

        attrset(COLOR_PAIR(CP_GOLD));
        if (g->mode == MODE_VS_AI) mvprintw(15, PANEL_X, "%-12s %s", "Algorithm", search_name(g->algorithm));
        attroff(COLOR_PAIR(CP_GOLD));
    }

    mvprintw(17, PANEL_X, "Level: %d", g->level);
    mvprintw(18, PANEL_X, "LEGEND");
    mvprintw(19, PANEL_X, "* relic +10");
    mvprintw(20, PANEL_X, "$ gold  +20");
    mvprintw(21, PANEL_X, "^ trap  -4");
    mvprintw(22, PANEL_X, "# wall  -2");
    mvprintw(23, PANEL_X, "R/B = home bases");

    mvprintw(25, 1, "Event: %-70.70s", g->message);
    if (show_help) {
        mvprintw(27, 1, "RED: WASD to turn   BLUE: IJKL / arrows to turn");
        mvprintw(28, 1, "Auto-move; touch relic to collect, pass over R/B to score.");
    } else {
        mvprintw(27, 1, "WASD / IJKL steer | one penalty per hit; turn to resume");
        mvprintw(28, 1, "P pause   H help   F fog   Q menu   R restart");
    }
    if (paused) {
        attron(A_BOLD);
        mvprintw(1, 56, "[PAUSED]");
        attroff(A_BOLD);
    }
    refresh();
}

/*Processes keys while the round is happening*/
static int process_key(Game *g, int key, int *pause, int *help, int *restart) {
    if (key == ERR || key == KEY_RESIZE) return 0;
    if (key >= 0 && key < 256) key = tolower((unsigned char)key);
    if (key == 'q') return -1;
    if (key == 'p') { *pause = !*pause; return 0; }
    if (key == 'h') { *help = !*help; return 0; }
    if (key == 'f') { g->fog_enabled = !g->fog_enabled; return 0; }
    if (key == 'r') { *restart = 1; return 0; }
    if (*pause) return 0;
    /* Map W/A/S/D to heading for RED (player 0).
       In MODE_LOCAL, map I/J/K/L (and optionally arrow keys) to
       heading for BLUE (player 1). Keep the global controls above.
       A single key selects heading; movement occurs on a world tick. */
    

    //RED MOVEMENTS
    if (key == 'a') game_set_heading(g, 0, -1, 0);
    if (key == 'w') game_set_heading(g, 0, 0, -1);
    if (key == 'd') game_set_heading(g, 0, 1, 0);
    if (key == 's') game_set_heading(g, 0, 0, 1);


    //BLUE MOVEMENTS
    if (g->mode == MODE_LOCAL){
        if (key == KEY_LEFT || key == 'j') game_set_heading(g, 1, -1, 0);
        if (key == KEY_UP || key == 'i') game_set_heading(g, 1, 0, -1);
        if (key == KEY_RIGHT || key == 'l') game_set_heading(g, 1, 1, 0);
        if (key == KEY_DOWN || key == 'k') game_set_heading(g, 1, 0, 1);
    }


    return 0;
}

/* Returns: 0=menu, 1=replay, 2=exit program.
Show end screen: scores, winner, leaderboard, and commands like Replay, Quit and Main Menu*/
static int end_screen(const Game *g, int save_ok) {
    timeout(100);
    for (;;) {
        erase();
        if (!terminal_ready()) { small_terminal_screen(); }
        else {
            color_on(CP_GOLD);
            mvprintw(2, 6, "================ ROUND COMPLETE ================");
            color_off(CP_GOLD);
            mvprintw(5, 8, "Mode: %s", mode_name(g->mode));
            attron(A_BOLD);
            attron(COLOR_PAIR(CP_RED));
            mvprintw(6, 8, "%s's Final Score: %d", g->robots[0].name, g->robots[0].score);
            attroff(COLOR_PAIR(CP_RED));
          
            if (g->mode != MODE_SOLO){
                /*Printing name and score information*/
                attron(COLOR_PAIR(CP_BLUE));
                mvprintw(7, 8, "%s's Final Score: %d", g->robots[1].name, g->robots[1].score);
                attroff(COLOR_PAIR(CP_BLUE));

                /*Printing winner*/
                attron(COLOR_PAIR(CP_GOLD));
                if ((g->robots[0].score) > (g->robots[1].score)) mvprintw(8, 8, "The winner is %s!", g->robots[0].name);
                else if ((g->robots[0].score) < (g->robots[1].score)) mvprintw(8, 8, "The winner is %s!", g->robots[1].name);
                else mvprintw(8, 8, "Draw!");
                attroff(COLOR_PAIR(CP_GOLD));
            }
            
            attroff(A_BOLD);
            mvprintw(12, 8, "%s", save_ok ?
                     "Scores saved in leaderboard.txt" :
                     "Unable to write leaderboard.txt (check permissions)");
            draw_leaderboard(8, 14, 6);
            mvprintw(23, 8, "R replay    M main menu    Q quit");
            refresh();
        }
        int key = getch();
        if (key == KEY_RESIZE) continue;
        if (key >= 0 && key < 256) key = tolower((unsigned char)key);
        if (key == 'r') return 1;
        if (key == 'm') return 0;
        if (key == 'q') return 2;
    }
}

static int play_round(const Options *options, unsigned int seed) {
    Game game;
    game_init(&game, seed, options->mode, options->algorithm,
              options->duration, options->fog,
              options->name_red, options->name_blue);
    long long started = current_milliseconds();
    long long last_tick = started;
    long long paused_at = 0;
    long long paused_total = 0;
    int paused = 0, show_help = 0, restart = 0, tick_index = 0;
    timeout(30);

    for (;;) {
        long long now = current_milliseconds();
        if (!terminal_ready()) {
            if (!paused) { paused = 1; paused_at = now; }
            small_terminal_screen();
        }
        int key = getch();
        if (key == KEY_RESIZE) continue;
        int was_paused = paused;
        if (terminal_ready()) {
            if (process_key(&game, key, &paused, &show_help, &restart) == -1)
                return 0;
            /* Drain queued presses; both humans can steer between ticks. */
            timeout(0);
            for (int n = 0; n < 15; ++n) {
                key = getch();
                if (key == ERR) break;
                if (process_key(&game, key, &paused, &show_help, &restart) == -1)
                    return 0;
            }
            timeout(30);
        }
        if (restart) return 1;
        now = current_milliseconds();
        if (!was_paused && paused) paused_at = now;
        if (was_paused && !paused) {
            paused_total += now - paused_at;
            last_tick = now; /* no burst of catch-up moves after pause */
        }
        long long elapsed = (paused ? paused_at : now) - started - paused_total;
        int seconds_left = options->duration - (int)(elapsed / 1000);
        if (seconds_left < 0) seconds_left = 0;
        if (!paused && seconds_left > 0 &&
            now - last_tick >= game_tick_ms(&game)) {
            world_tick(&game, tick_index++);
            last_tick = now; /* level changes adjust the very next interval */
        }
        render_game(&game, seconds_left, paused, show_help);
        if (!paused && seconds_left == 0) {
            int saved = save_score(game.robots[0].name, game.robots[0].score,
                                   mode_name(game.mode));
            if (game.mode == MODE_LOCAL)
                saved &= save_score(game.robots[1].name, game.robots[1].score,
                                    mode_name(game.mode));
            return end_screen(&game, saved);
        }
    }
}

/*Run game*/
void run_application(void) {
    Options options = {MODE_SOLO, SEARCH_BFS, 120, 1, "RED", "BLUE"};
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    prepare_color();
    unsigned int seed = (unsigned int)time(NULL);
    int exit_app = 0;

    while (!exit_app && pick_mode(&options)) {
        ask_name(options.name_red, sizeof(options.name_red), "Player RED - enter a name:");
        if (options.mode == MODE_LOCAL)
            ask_name(options.name_blue, sizeof(options.name_blue),
                     "Player BLUE - enter a name:");
        else if (options.mode == MODE_VS_AI)
            snprintf(options.name_blue, sizeof(options.name_blue), "AI");
        for (;;) {
            int outcome = play_round(&options, ++seed);
            if (outcome == 1) continue;
            if (outcome == 2) exit_app = 1;
            break;
        }
    }
    endwin();
}


