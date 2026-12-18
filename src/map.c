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

// ===== НАЧАЛО ЛР №5 | состояние героя в башне =====
#define STEP_COST 1
#define FLOOR_COST 5
#define GOLD_FACTOR 10
#define RESCUE_DIVISOR 2

static void draw(const Map *m, const Player *p, const Clock *time) {
    printf("\nHP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: %02d:00\n",
           p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold, m->floor, time->hour);
    printf("Сытость: %d/%d | День %d\n", p->hunger, FULL, time->day);
    for (int y = 0; y < m->height; ++y) {
        for (int x = 0; x < m->width; ++x)
            printf("%c ", x == p->x && y == p->y ? '@' : m->cells[y][x]);
        putchar('\n');
    }
    printf("@ — вы на [%c], D — выход, U — вверх, # T R — преграды, стрелки — ветер.\n",
           m->cells[p->y][p->x]);
}

static int exhausted(const Player *p, const Clock *time) {
    return p->stamina <= 0 || p->hp <= 0 || time->hour == BEDTIME;
}

static void pay_step(Player *p) {
    p->stamina -= STEP_COST;
    hunger_step(p);
}

static void climb(Player *p, Clock *time, int new_floor) {
    p->stamina -= FLOOR_COST;
    if (p->stamina < 0) p->stamina = 0;
    advance_hour(p, time);
    p->gold += GOLD_FACTOR * new_floor;
    printf("Этаж %d. Награда: %d.\n", new_floor, GOLD_FACTOR * new_floor);
}

static void rescue(Player *p) {
    int fee = p->gold / RESCUE_DIVISOR;
    p->gold -= fee;
    printf("Обморок! Спасатели забрали %d. Осталось золота: %d.\n", fee, p->gold);
}

// ===== НАЧАЛО ЛР №4 | шаг и сдвиг ветром, с расходами из ЛР №5 =====
static void walk(const Map *m, Player *p, const Clock *time, char cmd) {
    int dx, dy;
    if (!strchr("wasd", cmd) || !direction(cmd, &dx, &dy)) {
        puts("Неизвестная команда.");
        return;
    }
    if (!move_one(m, p, dx, dy)) { puts("Путь закрыт."); return; }
    pay_step(p);
    char tile = m->cells[p->y][p->x];
    if (!strchr(WIND_SIGNS, tile)) return;
    direction(tile, &dx, &dy);
    puts("Сквозняк!");
    for (int i = 0; i < WIND_PUSH && !exhausted(p, time); ++i) {
        if (!move_one(m, p, dx, dy)) break;
        pay_step(p);
        if (m->cells[p->y][p->x] == 'U') break;
    }
}

// ===== КОНЕЦ ЛР №4 | шаг и сдвиг ветром, с расходами из ЛР №5 =====

void start_adventure(Player *p, Clock *time) {
    if (!p || exhausted(p, time)) { puts("Поход недоступен. Создайте героя или поспите."); return; }
    Map *m = create_map(1);
    if (!m) { puts("Не хватает памяти для карты."); return; }
    generate(m, p);
    for (;;) {
        draw(m, p, time);
        char line[MAX_LINE_LEN];
        if (!read_line("WASD — шаг, E — еда, Q — домой на D: ", line, sizeof line)) break;
        if (line[1]) { puts("Введите одну клавишу."); continue; }
        char cmd = (char)tolower((unsigned char)line[0]);
        if (cmd == 'e') { eat(p); continue; }
        if (cmd == 'q') {
            if (m->cells[p->y][p->x] == 'D') { puts("Вернулись домой."); break; }
            puts("Для выхода встаньте на D.");
            continue;
        }
        walk(m, p, time, cmd);
        if (exhausted(p, time)) { rescue(p); break; }
        if (m->cells[p->y][p->x] == 'U') {
            int next = m->floor + 1;
            free_map(m);
            m = NULL;
            climb(p, time, next);
            if (exhausted(p, time)) { rescue(p); break; }
            m = create_map(next);
            if (!m) { puts("Не хватает памяти для карты."); break; }
            generate(m, p);
        }
    }
    free_map(m);
    p->x = p->y = 0;
}
// ===== КОНЕЦ ЛР №5 | состояние героя в башне =====
