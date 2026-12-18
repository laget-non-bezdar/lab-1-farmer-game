#ifndef SAVE_H
#define SAVE_H
#include "player.h"

#define SAVE_PATH "save.txt"
int save_game(const Player *p, Clock clock);
Player *load_game(const char *path, Player *old, Clock *clock, int godmode);
#endif
