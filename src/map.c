#include "map.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

// ===== НАЧАЛО ЛР №4 | башня и сквозняк =====
#define MIN_MAP_SIZE 8
#define MAX_MAP_SIZE 15
#define OBSTACLE_CHANCE 15
#define WIND_CHANCE 10
#define WIND_PUSH 3
#define WIND_SIGNS "^v<>"

static int random_size(void) {
    return MIN_MAP_SIZE + rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1);
}

Map *create_map(int floor) {
    Map *m = calloc(1, sizeof *m);
    if (!m) return NULL;
    m->floor = floor;
    m->width = random_size();
    m->height = random_size();
    m->cells = calloc(m->height, sizeof *m->cells);
    if (!m->cells) { release(m); return NULL; }
    for (int y = 0; y < m->height; ++y) {
        m->cells[y] = malloc(m->width * sizeof(char));
        if (!m->cells[y]) { free_map(m); return NULL; }
    }
    return m;
}

void free_map(Map *m) {
    if (!m) return;
    // calloc обнуляет указатели ещё не созданных строк. free(NULL) безопасен.
    for (int y = 0; y < m->height; ++y) free(m->cells[y]);
    free(m->cells);
    release(m);
}

static void generate(Map *m, Player *p) {
    for (int y = 0; y < m->height; ++y) {
        for (int x = 0; x < m->width; ++x) {
            int roll = rand() % 100;
            char tile = '.';
            if (!x || !y || x == m->width-1 || y == m->height-1) tile = '#';
            else if (roll < OBSTACLE_CHANCE) tile = rand() % 2 ? 'R' : 'T';
            else if (roll < OBSTACLE_CHANCE + WIND_CHANCE)
                tile = WIND_SIGNS[rand() % (sizeof WIND_SIGNS - 1)];
            m->cells[y][x] = tile;
        }
    }
    p->x = 1 + rand() % (m->width - 2);
    p->y = 1 + rand() % (m->height - 2);
    int x, y;
    do {
        x = 1 + rand() % (m->width - 2);
        y = 1 + rand() % (m->height - 2);
    } while (x == p->x && y == p->y);
    // Оставляем свободный путь от D до U, даже если препятствий много.
    for (int i = p->x; i != x; i += i < x ? 1 : -1) m->cells[p->y][i] = '.';
    for (int j = p->y; j != y; j += j < y ? 1 : -1) m->cells[j][x] = '.';
    m->cells[p->y][x] = '.';
    m->cells[p->y][p->x] = 'D';
    m->cells[y][x] = 'U';
}

static int move_one(const Map *m, Player *p, int dx, int dy) {
    int x = p->x + dx, y = p->y + dy;
    if (x < 0 || y < 0 || x >= m->width || y >= m->height) return 0;
    if (strchr("#TR", m->cells[y][x])) return 0;
    p->x = x;
    p->y = y;
    return 1;
}

// Команды с клавиатуры и стрелки ветра задают одинаковые направления.
static int direction(char c, int *dx, int *dy) {
    *dx = *dy = 0;
    switch (c) {
        case 'w': case '^': *dy = -1; break;
        case 's': case 'v': *dy =  1; break;
        case 'a': case '<': *dx = -1; break;
        case 'd': case '>': *dx =  1; break;
        default: return 0;
    }
    return 1;
}
// ===== КОНЕЦ ЛР №4 | башня и сквозняк =====
