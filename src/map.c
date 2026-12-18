#include "map.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

// ===== НАЧАЛО ЛР №4 | башня и сквозняк =====
#define MIN_MAP_SIZE 8
#define MAX_MAP_SIZE 15
#define CELLS_PER_OBJECT 5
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
    free_entities(m->entities);
    free(m->cells);
    release(m);
}

// ЛР №6. Перемешиваем только доступные для размещения клетки.
// Коридор между D и U заранее отмечен пробелами и не попадёт в список.
static int populate(Map *m) {
    typedef struct Point { int x, y; } Point;
    Point spots[MAX_MAP_SIZE * MAX_MAP_SIZE];
    int n = 0;
    for (int y = 1; y < m->height - 1; ++y) {
        for (int x = 1; x < m->width - 1; ++x) {
            char *cell = &m->cells[y][x];
            if (*cell == ' ') *cell = '.';
            else if (*cell == '.') spots[n++] = (Point){x, y};
        }
    }
    int count = (m->width - 2) * (m->height - 2) / CELLS_PER_OBJECT;
    if (count > n) count = n;
    if (count < TYPE_COUNT) return 0;
    m->entities = calloc(count, sizeof *m->entities);
    if (!m->entities) return 0;
    m->count = count;
    for (int i = 0; i < count; ++i) {
        int index = rand() % n;
        Point pos = spots[index];
        spots[index] = spots[--n]; // Эту позицию больше не выбираем.
        Entity *e = &m->entities[i];
        *e = make_entity(i % TYPE_COUNT, pos.x, pos.y, m->floor);
        m->cells[pos.y][pos.x] = e->symbol;
    }
    return 1;
}

static int generate(Map *m, Player *p) {
    for (int y = 0; y < m->height; ++y) {
        for (int x = 0; x < m->width; ++x) {
            int border = !x || !y || x == m->width - 1 || y == m->height - 1;
            m->cells[y][x] = border ? '#' : '.';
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
    for (int i = p->x; i != x; i += i < x ? 1 : -1) m->cells[p->y][i] = ' ';
    for (int j = p->y; j != y; j += j < y ? 1 : -1) m->cells[j][x] = ' ';
    m->cells[p->y][x] = ' ';
    m->cells[p->y][p->x] = 'D';
    m->cells[y][x] = 'U';
    // Стрелки размещаем вне коридора, оставляя места всем типам сущностей.
    int spare = (m->height - 2) * (m->width - 2) / 2;
    for (int j = 1; j < m->height - 1 && spare; ++j)
        for (int i = 1; i < m->width - 1 && spare; ++i)
            if (m->cells[j][i] == '.' && rand() % PERCENT < WIND_CHANCE) {
                m->cells[j][i] = WIND_SIGNS[rand() % (sizeof WIND_SIGNS - 1)];
                --spare;
            }
    return populate(m);
}

static int move_one(const Map *m, Player *p, int dx, int dy) {
    int x = p->x + dx, y = p->y + dy;
    if (x < 0 || y < 0 || x >= m->width || y >= m->height) return 0;
    if (strchr("#TRM+", m->cells[y][x])) return 0;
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

static void clear_frame(void) {
#ifdef _WIN32
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode;
    if (!GetConsoleMode(out, &mode) ||
        !SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) return;
#else
    if (!isatty(STDOUT_FILENO)) return;
#endif
    printf("\033[2J\033[H");
}

static void draw(const Map *m, const Player *p, const Clock *clock) {
    clear_frame();
    if (p->godmode) puts("GODMODE | HP и силы не расходуются, рекорды отключены.");
    printf("Этаж %d | День %d, %02d:00 | @ на [%c] | D выход, U вверх\n",
           m->floor, clock->day, clock->hour, m->cells[p->y][p->x]);
    for (int y = 0; y < m->height; ++y) {
        for (int x = 0; x < m->width; ++x)
            printf("%c ", x == p->x && y == p->y ? '@' : m->cells[y][x]);
        putchar('\n');
    }
    puts("T дерево, R камень, + аптечка, M враг, стрелки — ветер");
    printf("HP: %d/%d | Силы: %d/%d | Сытость: %d/%d | Золото: %d\n",
           p->hp, p->max_hp, p->stamina, p->max_stamina, p->hunger, FULL, p->gold);
    printf("Уровень %d | Опыт %d/%d | Атака %d | Защита %d\n",
           p->level, p->exp, p->level * XP_FACTOR, p->attack, p->defense);
    printf("Последнее событие: %s\n", m->event);
}

static int exhausted(const Player *p, const Clock *time) {
    return p->stamina <= 0 || p->hp <= 0 || time->hour == BEDTIME;
}

static void pay_step(Player *p) {
    if (!p->godmode) p->stamina -= STEP_COST;
    hunger_step(p);
}

static void climb(Player *p, Clock *time, int new_floor) {
    if (!p->godmode) p->stamina -= FLOOR_COST;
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
static void walk(Map *m, Player *p, const Clock *time, char cmd) {
    int dx, dy;
    if (!strchr("wasd", cmd) || !direction(cmd, &dx, &dy)) {
        puts("Неизвестная команда.");
        return;
    }
    if (!move_one(m, p, dx, dy)) { strcpy(m->event, "Путь закрыт."); return; }
    strcpy(m->event, "Шаг.");
    pay_step(p);
    char tile = m->cells[p->y][p->x];
    if (!strchr(WIND_SIGNS, tile)) return;
    direction(tile, &dx, &dy);
    strcpy(m->event, "Сквозняк!");
    for (int i = 0; i < WIND_PUSH && !exhausted(p, time); ++i) {
        if (!move_one(m, p, dx, dy)) break;
        pay_step(p);
        if (m->cells[p->y][p->x] == 'U') break;
    }
}

// ===== КОНЕЦ ЛР №4 | шаг и сдвиг ветром, с расходами из ЛР №5 =====

// ===== КОНЕЦ ЛР №5 | состояние героя в башне =====

// ===== НАЧАЛО ЛР №6 | Цикл похода и дневник =====
typedef struct Trip {
    int resources, kills;
} Trip;

static char input_command(void) {
    char line[MAX_LINE_LEN];
    if (!read_line("WASD — шаг/действие, E — еда, Q — домой на D: ", line, sizeof line))
        return 0;
    return line[1] ? '?' : (char)tolower((unsigned char)line[0]);
}

static void update(Map *m, Player *p, Clock *clock, Trip *trip,
                   char cmd, char names[][MAX_NAME_LEN]) {
    int dx, dy;
    if (cmd == 'e') {
        eat(p, m->event);
        return;
    }
    if (!strchr("wasd", cmd) || !direction(cmd, &dx, &dy)) {
        strcpy(m->event, cmd == 'q' ? "Для выхода встаньте на D." : "Нужна одна клавиша WASD/E/Q.");
        return;
    }
    Entity *e = entity_at(m->entities, m->count, p->x + dx, p->y + dy);
    if (!e) {
        walk(m, p, clock, cmd);
        if (p->hunger < LOW_FOOD && p->hp > 0) strcat(m->event, " Голод! E — поесть.");
        return;
    }
    interact(p, e, names, m->event);
    if (!e->is_alive) {
        m->cells[e->y][e->x] = '.';
        if (e->type == ENT_MONSTER) ++trip->kills;
        else if (e->type != ENT_HEAL) ++trip->resources;
    }
}

static void report(const Player *p, int day, int floor, Trip trip, const char *reason) {
    FILE *file = fopen("diary.txt", "a");
    if (!file) { puts("Не удалось открыть diary.txt."); return; }
    int result = fprintf(file, "%s | День %d | Этаж %d | Ресурсы: %d | Победы: %d | %s\n",
                         p->name, day, floor, trip.resources, trip.kills, reason);
    if (fclose(file) || result < 0) puts("Ошибка записи отчёта.");
    else puts("Отчёт добавлен в diary.txt.");
}

static Map *enter_floor(int floor, Player *p) {
    Map *m = create_map(floor);
    if (!m || !generate(m, p)) {
        free_map(m);
        puts("Не удалось создать этаж.");
        return NULL;
    }
    m->entered = time(NULL);
    if (!p->godmode && floor > p->stats.best_floor) p->stats.best_floor = floor;
    if (floor == 1) strcpy(m->event, "Идите к объекту, чтобы взаимодействовать.");
    else snprintf(m->event, sizeof m->event, "Подъём! +%d золота.", GOLD_FACTOR * floor);
    return m;
}

void start_adventure(Player *p, Clock *clock, char names[][MAX_NAME_LEN]) {
    if (!p || exhausted(p, clock)) { puts("Поход недоступен. Создайте героя или поспите."); return; }
    Trip trip = {0};
    int floor = 1;
    Map *m = enter_floor(floor, p);
    if (!m) return;
    draw(m, p, clock);
    for (;;) {
        char cmd = input_command();
        if (!cmd || (cmd == 'q' && m->cells[p->y][p->x] == 'D')) {
            report(p, clock->day, floor, trip, "Возвращение");
            puts("Вернулись домой.");
            break;
        }
        update(m, p, clock, &trip, cmd, names);
        if (!exhausted(p, clock) && m->cells[p->y][p->x] == 'U') {
            // ЛР №7. Выход по Q и обморок не дают рекорд скорости.
            int seconds = seconds_since(m->entered);
            if (!p->godmode && (p->stats.best_seconds < 0 || seconds < p->stats.best_seconds))
                p->stats.best_seconds = seconds;
            free_map(m);
            m = NULL;
            climb(p, clock, ++floor);
            if (!exhausted(p, clock)) {
                m = enter_floor(floor, p);
                if (!m) break;
                size_t used = strlen(m->event);
                snprintf(m->event + used, sizeof m->event - used, " Этаж пройден за %d с.", seconds);
            }
        }
        if (exhausted(p, clock)) {
            if (m) puts(m->event);
            report(p, clock->day, floor, trip, "Обморок");
            rescue(p);
            ++clock->day;
            clock->hour = START_HOUR;
            p->hp = p->max_hp;
            p->stamina = p->max_stamina;
            break;
        }
        draw(m, p, clock);
    }
    free_map(m);
    p->x = p->y = 0;
}
// ===== КОНЕЦ ЛР №6 | Цикл похода и дневник =====
