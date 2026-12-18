#ifndef MAP_H
#define MAP_H
#include "player.h"
// ===== НАЧАЛО ЛР №5 | карта в памяти =====
typedef struct Map {
    char **cells;
    int width, height, floor;
} Map;
Map *create_map(int floor);
void free_map(Map *map);
void start_adventure(Player *p, Clock *time);
// ===== КОНЕЦ ЛР №5 | карта в памяти =====
#endif
