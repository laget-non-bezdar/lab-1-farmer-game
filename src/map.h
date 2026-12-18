#ifndef MAP_H
#define MAP_H
#include "entity.h"
// ===== НАЧАЛО ЛР №5 | карта в памяти =====
typedef struct Map {
    Entity *entities;
    int count;
    time_t entered;
    char event[MAX_LINE_LEN];
    char **cells;
    int width, height, floor;
} Map;
Map *create_map(int floor);
void free_map(Map *map);
void start_adventure(Player *p, Clock *clock, char names[][MAX_NAME_LEN]);
// ===== КОНЕЦ ЛР №5 | карта в памяти =====
#endif
