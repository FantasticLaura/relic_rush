RELIC RUSH: THE ANCIENT VAULT
COMP0204 - Introduction to Programming for Robotics and AI - Assessment #5

Name: Laura G. Azzimonti Lillo

##########################################################################
BUILD AND RUN
##########################################################################
Platform: Ubuntuu (version: 26.04.01 LTS) in VirtualBox with ncurses library. 

1. Install (only once): 
    sudo apt update
    sudo apt install build-essential libncurses-dev

2. Build:
    make

3. Run:
    ./relic_rush

4. Remove files:
    make clean

* (2) and (4) can be combined to the same command: make clean && make

WARNING: The terminal must be at least 80 cols x 30 rows.

##########################################################################
CONTROLS
##########################################################################

Menu:
    1 / 2 / 3       solo / two players / AI
    A               change AI pathfinding algorithm
    F               toggle fog
    T               change time from pre-defined settings
    +/-             adjust time by 10s (30s to 300s)
    Q               Exit

In game:
    W A S D         player 1 (RED) Steering
    I J K L/arrows  player 2 (Blue) Steering
    P               pause     
    H               help
    F               fog
    R               restart
    Q               back to menu screen  

##########################################################################
FILES
##########################################################################

main.c              program entry point
types.h             shared constants, structs, enums
game.c/game.h       game rules: map set-up, movement, relics, walls,
                    levels, and moving walls
ai.c/ai.h           BFS, Dijkstra, A* and AI robot
leaderboard.c/      Reading, updating, and writing leaderboard.txt file
leaderboard.h
ui.c/ui.h           ncurses menu, drawing, screens, input and game loop
Makefile            build instructions and command for running the
                    program

##########################################################################
FEATURES
##########################################################################

Core (required features):
- Heading-based movement: keys only steer, automatic movement, robots
move every tick
- 6 relics (* = 10, $ = 20): automatic pick-up and delivery, only one
relic can be carry at a time.
- 5 levels: every 5 combined deliveries there is a level upgrade, the 
game speeds up, there are more traps and ruins.
- Penalties: wall/boundary -2, robot -1 (once per hit), traps (-4)
- Three modes: solo, two-player mode on one keyboard, human vs AI which
uses either BFS, Dijkstra or A* (traps cost more so weighted AI avoids
them).
- HUD, pause/help/restart, game-over screen with the winner.
- Leaderboard: top 10 scores displayed and stored in leaderboard.txt

My own features:
- Moving walls: from level 3, some walls move around the map, and with
level progression, more walls move. A wall only moves if the map stays
connected, and a robot blocked by a wall continues automatically if the
wall moves away.
- Fog-aware AI: with fog on, the AI only targets relics that are
unhidden, and explores the nearest unexplored cell otherwise.
- Adjusted round time with +/- on the menu.
