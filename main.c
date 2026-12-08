/*
main.c
Purpose: Entry Point of the program, sets up locale and runs the game
*/

#include <locale.h>
#include "ui.h"

int main(void) {
    setlocale(LC_ALL, "");
    run_application();
    return 0;
}