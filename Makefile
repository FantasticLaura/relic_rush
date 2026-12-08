#Makefile for Relic Rush by Laura G. Azzimonti Lillo

CC = gcc #Use the GCC compiler
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic #use the C11 verion of C, turn on warning, warns if the program uses properties of the compilor which are not standard part of C (to make it mroe compatible wiht other OS) 
LDLIBS = -lncurses #link to ncurses library.
OBJS = main.o game.o ai.o leaderboard.o ui.o #all the object files (product of compiling a/many source file(s))
#format of "gcc -std=c11 -Wall -Wextra -Wpedantic main.o game.o ai.o leaderboard.o ui.o -lncurses -o relic_rush"
#linking
relic_rush: $(OBJS) #the target
	$(CC) $(CFLAGS) $(OBJS) $(LDLIBS) -o relic_rush

#Establish what each object file is built from. Only runs (compiels them again) when there has been changes, no linking
main.o : main.c ui.h
game.o : game.c game.h types.h ai.h
ai.o: ai.c ai.h game.h types.h
leaderboard.o: leaderboard.c leaderboard.h types.h
ui.o: ui.c ui.h game.h leaderboard.h types.h

#Cleans (erases) the builder files to start from scratch each time.
clean:
	rm -f $(OBJS) relic_rush

.PHONY: clean #tells Make that clean is a command and not a file so that it executes it.