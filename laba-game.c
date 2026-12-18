// ЛР №1 
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <limits.h>
#include <errno.h>
#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#else
#include <unistd.h>
#endif

// Общие объявления. В версии для сдачи это заголовочные файлы.

#define MAX_ITEMS 10
#define MAX_NAME_LEN 64
#define MAX_LINE_LEN 256
#define START_DAY 1
#define START_HOUR 8
#define HOURS_IN_DAY 24
#define BEDTIME 2

typedef struct Clock {
    int day, hour;
} Clock;

int read_line(const char *prompt, char *line, int capacity);
int read_number(const char *prompt, int min, int max, int *out);
int load_items(char names[][MAX_NAME_LEN]);
int find_item_id(char names[][MAX_NAME_LEN], const char *name);
void unpack_map_task(void);
void release(void *address);

typedef struct Stats {
    int steps, trees, rocks, heals, kills, best_floor;
    int max_hit, max_loss;
    int best_seconds; // -1 означает, что ещё не пройден ни один этаж.
    int played;
} Stats;

#define INVENTORY_SIZE 10
#define START_HP 100
#define START_STAMINA 50
enum Item { EMPTY, WOOD, ROCK, SEED, CAN, HOE, APPLE, WHEAT, MILK, COIN };

// ЛР №6. Вариант 10. Уровень хранится отдельно от номера этажа.
#define BASE_ATTACK 5
#define BASE_DEFENSE 2
#define XP_FACTOR 20
#define HP_GAIN 10
#define ATTACK_GAIN 2
#define DEFENSE_GAIN 1
#define RESOURCE_XP 5
#define MONSTER_XP 10

typedef struct Player {
    int attack, defense, exp, level;
    Stats stats;
    time_t session_start;
    int godmode; // Только на время запуска. В файл не попадает.
    char name[MAX_NAME_LEN];
    int hp, max_hp;
    int stamina, max_stamina;
    int gold, x, y;
    int hunger, steps_in_group; // Сытость и число пройденных клеток в текущей пятёрке.
    int inventory[INVENTORY_SIZE];
} Player;

#define FULL 100
#define LOW_FOOD 20
#define STEPS_PER_COST 5
#define HOURLY_COST 5
#define WALK_COST 5
#define HUNGER_DAMAGE 2
typedef struct Food {
    const char *name;
    int satiety, energy;
} Food;
void gain_exp(Player *p, int amount);
void eat(Player *p, char *event);
int seconds_since(time_t start);
int played_seconds(const Player *p);
void show_stats(const Player *p);
void finish_player(Player *p);
void hunger_step(Player *p);

Player *create_player(const char *name);
void show_card(const Player *p, Clock time, char names[][MAX_NAME_LEN]);
void manage_bag(Player *p, int choice, char names[][MAX_NAME_LEN]);
void search_bag(const Player *p, char names[][MAX_NAME_LEN]);
void write_diary(const Player *p, Clock time, char names[][MAX_NAME_LEN]);
void time_menu(Player *p, Clock *time);
void advance_hour(Player *p, Clock *time);

#define PERCENT 100
enum EntityType { ENT_TREE, ENT_ROCK, ENT_HEAL, ENT_MONSTER, TYPE_COUNT };
typedef struct Entity {
    enum EntityType type;
    char symbol;
    int x, y, hp, max_hp, attack, defense, drop_item_id, is_alive;
} Entity;

Entity make_entity(enum EntityType type, int x, int y, int floor);
Entity *entity_at(Entity *list, int count, int x, int y);
void interact(Player *p, Entity *e, char names[][MAX_NAME_LEN], char *event);
void free_entities(Entity *list);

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

#define SAVE_PATH "save.txt"
int save_game(const Player *p, Clock clock);
Player *load_game(const char *path, Player *old, Clock *clock, int godmode);

typedef struct Options {
    const char *path, *name;
    unsigned seed;
    int godmode, help, has_seed;
} Options;
int parse_options(int argc, char *argv[], Options *options);
void usage(void);

static void pay_step(Player *p);
static int exhausted(const Player *p, const Clock *time);

// ===== НАЧАЛО ЛР №2 | Рюкзак =====

// рюкзак и дубликаты
static void print_bag(FILE *out, const Player *p, char names[][MAX_NAME_LEN]) {
    for (int i = 0; i < INVENTORY_SIZE; ++i) {
        int id = p->inventory[i];
        fprintf(out, "Слот %d: [%d] %s\n", i, id, names[id]);
    }
}

static int remove_duplicates(Player *p) {
    int removed = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (p->inventory[i] == EMPTY) continue;
        for (int j = i + 1; j < INVENTORY_SIZE; j++) {
            if (p->inventory[i] == p->inventory[j]) {
                p->inventory[j] = EMPTY;
                ++removed;
            }
        }
    }
    return removed;
}

void manage_bag(Player *p, int choice, char names[][MAX_NAME_LEN]) {
    print_bag(stdout, p, names);
    if (choice == 6) {
        printf("Убрано дубликатов: %d\n", remove_duplicates(p));
    } else {
        int slot, id = EMPTY;
        if (!read_number("Номер слота: ", 0, INVENTORY_SIZE - 1, &slot)) return;
        if (choice == 4) {
            for (int i = 1; i < MAX_ITEMS; ++i) printf("%d — %s\n", i, names[i]);
            if (!read_number("ID предмета: ", 1, MAX_ITEMS - 1, &id)) return;
        }
        p->inventory[slot] = id;
    }
    print_bag(stdout, p, names);
}

// ===== КОНЕЦ ЛР №2 =====

// ===== НАЧАЛО ЛР №3 | Файлы и поиск =====

// каталог и распаковка
int load_items(char names[][MAX_NAME_LEN]) {
    const char defaults[MAX_ITEMS][MAX_NAME_LEN] = {
        "Пусто","Дерево","Камень","Семена","Лейка","Мотыга",
        "Яблоко","Пшеница","Молоко","Золотая_монета"
    };
    memcpy(names, defaults, sizeof defaults);
    FILE *file = fopen("items.txt", "r");
    if (!file) return 0;
    char line[MAX_LINE_LEN], name[MAX_NAME_LEN], extra;
    int seen[MAX_ITEMS] = {0}, count = 0;
    while (fgets(line, sizeof line, file)) {
        if (!strchr(line, '\n') && !feof(file)) { count = -1; break; }
        int id;
        if (sscanf(line, "%3d %63s %c", &id, name, &extra) != 2 ||
            id < 0 || id >= MAX_ITEMS || seen[id]) {
            count = -1;
            break;
        }
        seen[id] = 1;
        strcpy(names[id], name);
        ++count;
    }
    int ok = !ferror(file) && count == MAX_ITEMS;
    fclose(file);
    if (!ok) memcpy(names, defaults, sizeof defaults);
    return ok;
}

int find_item_id(char names[][MAX_NAME_LEN], const char *name) {
    for (int i = 0; i < MAX_ITEMS; ++i)
        if (!strcmp(names[i], name)) return i;
    return -1;
}

// ЛР 3. Например, 3#2. превращается в ###..
static int decode(const char *line, char *out) {
    int length = 0;
    while (*line) {
        int count = 0;
        while (isdigit((unsigned char)*line)) {
            count = count * 10 + (*line++ - '0');
            if (count >= MAX_LINE_LEN - length) return -1;
        }
        if (!count || !*line) return -1;
        memset(out + length, *line++, count);
        length += count;
    }
    out[length] = '\0';
    return length;
}

void unpack_map_task(void) {
    FILE *in = fopen("input.txt", "r");
    if (!in) { puts("Не найден input.txt."); return; }
    FILE *out = fopen("output.txt", "w");
    if (!out) { fclose(in); puts("Не удалось создать output.txt."); return; }
    char line[MAX_LINE_LEN], row[MAX_LINE_LEN];
    int width = -1, n = 0, ok = 1;
    while (fgets(line, sizeof line, in)) {
        ++n;
        size_t len = strcspn(line, "\r\n");
        int overflow = !line[len] && !feof(in);
        line[len] = '\0';
        int size = overflow ? -1 : decode(line, row);
        if (size <= 0 || (width != -1 && width != size)) {
            printf("Ошибка карты в строке %d.\n", n);
            fprintf(out, "Ошибка карты в строке %d.\n", n);
            ok = 0;
            break;
        }
        width = size;
        puts(row);
        fprintf(out, "%s\n", row);
    }
    if (!n || ferror(in) || ferror(out)) { puts("Пустой файл или ошибка ввода-вывода."); ok = 0; }
    fclose(in);
    if (fclose(out)) puts("Ошибка записи output.txt.");
    else if (ok) printf("Карта распакована в output.txt. Ширина %d.\n", width);
}

// поиск и дневник
void search_bag(const Player *p, char names[][MAX_NAME_LEN]) {
    char query[MAX_NAME_LEN];
    if (!read_line("Название из каталога: ", query, sizeof query)) return;
    int id = find_item_id(names, query);
    if (id < 0) { puts("Предмета нет в каталоге."); return; }
    int found = 0;
    for (int i = 0; i < INVENTORY_SIZE; ++i) {
        if (p->inventory[i] == id) {
            printf("%s в слоте %d\n", query, i);
            ++found;
        }
    }
    printf("Найдено: %d\n", found);
}

static void summary(FILE *out, const Player *p, Clock time, char names[][MAX_NAME_LEN]) {
    fprintf(out, "%s | День %d, %02d:00 | HP: %d/%d | Выносливость: %d/%d | Золото: %d\n",
            p->name, time.day, time.hour, p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold);
    fprintf(out, "Сытость: %d/%d\n", p->hunger, FULL);
    fprintf(out, "Уровень %d | Опыт %d/%d | Атака %d | Защита %d\n",
            p->level, p->exp, p->level * XP_FACTOR, p->attack, p->defense);
    print_bag(out, p, names);
}

void write_diary(const Player *p, Clock time, char names[][MAX_NAME_LEN]) {
    FILE *file = fopen("diary.txt", "a");
    if (!file) { puts("Не удалось открыть diary.txt."); return; }
    summary(file, p, time, names);
    int failed = ferror(file);
    if (fclose(file) || failed) puts("Ошибка записи.");
    else { summary(stdout, p, time, names); puts("Запись добавлена в diary.txt."); }
}

// ===== КОНЕЦ ЛР №3 =====

// ===== НАЧАЛО ЛР №4 | Башня и сквозняк =====

// башня и сквозняк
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

// шаг и сдвиг ветром, с расходами из ЛР №5
static void walk(Map *m, Player *p, const Clock *time, char cmd) {
    int dx, dy;
    if (!direction(cmd, &dx, &dy)) return;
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

// ===== КОНЕЦ ЛР №4 =====

// ===== НАЧАЛО ЛР №5 | Герой, часы, питание =====

// проверка ввода и освобождение памяти
// Возвращаем 0 только при завершении ввода. Длинную строку дочитываем целиком.
int read_line(const char *prompt, char *line, int capacity) {
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);
        if (!fgets(line, capacity, stdin)) return 0;
        size_t n = strcspn(line, "\r\n");
        if (line[n] == '\0' && !feof(stdin)) {
            int c = getchar();
            if (c != '\n' && c != EOF) {
                while (c != '\n' && c != EOF) c = getchar();
                puts("Строка слишком длинная.");
                continue;
            }
        }
        line[n] = '\0';
        if (strspn(line, " \t") < n) return 1;
        puts("Введите непустую строку.");
    }
}

int read_number(const char *prompt, int min, int max, int *out) {
    char line[MAX_LINE_LEN];
    while (read_line(prompt, line, sizeof line)) {
        char *end;
        errno = 0;
        long value = strtol(line, &end, 10);
        if (end != line && !errno && value >= min && value <= max) {
            while (isspace((unsigned char)*end)) ++end;
            if (!*end) {
                *out = (int)value;
                return 1;
            }
        }
        printf("Нужно целое число от %d до %d.\n", min, max);
    }
    return 0;
}

// Сохраняем адрес в виде текста до free, чтобы не читать освобождённый указатель.
void release(void *address) {
    if (!address) return;
    char label[64];
    snprintf(label, sizeof label, "%p", address);
    free(address);
    printf("Память структуры по адресу %s освобождена\n", label);
}

// создание героя
Player *create_player(const char *name) {
    Player *p = calloc(1, sizeof *p);
    if (!p) return NULL;
    snprintf(p->name, sizeof p->name, "%s", name);
    p->hp = p->max_hp = START_HP;
    p->hunger = FULL;
    p->level = 1;
    p->session_start = time(NULL);
    p->stats.best_seconds = -1;
    p->attack = BASE_ATTACK;
    p->defense = BASE_DEFENSE;
    p->stamina = p->max_stamina = START_STAMINA;
    int start[INVENTORY_SIZE] = {WOOD, ROCK, WOOD, SEED, EMPTY, ROCK, APPLE, SEED, WOOD, CAN};
    memcpy(p->inventory, start, sizeof start);
    return p;
}

// вариант 10, питание
static void lose_food(Player *p, int cost) {
    p->hunger -= cost;
    if (p->hunger < 0) p->hunger = 0;
}

void hunger_step(Player *p) {
    if (!p->godmode) ++p->stats.steps;
    if (++p->steps_in_group == STEPS_PER_COST) {
        p->steps_in_group = 0;
        lose_food(p, WALK_COST);
    }
    if (!p->godmode && p->hunger < LOW_FOOD) {
        p->hp -= HUNGER_DAMAGE;
        if (p->hp < 0) p->hp = 0;
        puts("Голод! Вы теряете здоровье. Нажмите E, чтобы поесть.");
    }
}

void eat(Player *p, char *event) {
    strcpy(event, "Приём пищи отменён.");
    const Food menu[MAX_ITEMS] = {
        [APPLE] = {"Яблоко", 30, 10},
        [WHEAT] = {"Пшеница", 10, 5},
        [MILK] = {"Молоко", 20, 15}
    };
    int available = 0;
    for (int i = 0; i < INVENTORY_SIZE; ++i) {
        Food f = menu[p->inventory[i]];
        if (f.name) {
            printf("%d. %s (сытость +%d, силы +%d)\n", i, f.name, f.satiety, f.energy);
            ++available;
        }
    }
    if (!available) { strcpy(event, "В рюкзаке нет еды."); return; }
    int slot;
    if (!read_number("Слот с едой (-1 отмена): ", -1, INVENTORY_SIZE-1, &slot) || slot < 0)
        return;
    Food f = menu[p->inventory[slot]];
    if (!f.name) { strcpy(event, "В этом слоте нет еды."); return; }
    if (p->hunger == FULL && p->stamina == p->max_stamina) {
        strcpy(event, "Вы уже сыты и полны сил.");
        return;
    }
    p->hunger += f.satiety;
    if (p->hunger > FULL) p->hunger = FULL;
    p->stamina += f.energy;
    if (p->stamina > p->max_stamina) p->stamina = p->max_stamina;
    p->inventory[slot] = EMPTY;
    snprintf(event, MAX_LINE_LEN, "Съедено: %s. Сытость: %d. Силы: %d.", f.name, p->hunger, p->stamina);
}

// карточка и режим дня
void show_card(const Player *p, Clock time, char names[][MAX_NAME_LEN]) {
    summary(stdout, p, time, names);
}

void advance_hour(Player *p, Clock *time) {
    if (time->hour == BEDTIME) return;
    if (++time->hour == HOURS_IN_DAY) {
        time->hour = 0;
        ++time->day;
    }
    lose_food(p, HOURLY_COST);
}

void time_menu(Player *p, Clock *time) {
    int action, hours;
    printf("День %d, %02d:00\n", time->day, time->hour);
    if (!read_number("1 — часы, 2 — ждать, 3 — спать, 0 — назад: ", 0, 3, &action)) return;
    if (action == 2) {
        if (time->hour == BEDTIME) { puts("Уже 02:00. Пора спать."); return; }
        if (!read_number("Сколько часов ждать? ", 1, INT_MAX, &hours)) return;
        while (hours-- > 0 && time->hour != BEDTIME) advance_hour(p, time);
    } else if (action == 3) {
        ++time->day;
        time->hour = START_HOUR;
        p->hp = p->max_hp;
        p->stamina = p->max_stamina;
        puts("Сон восстановил здоровье и выносливость.");
    }
    printf("День %d, %02d:00\n", time->day, time->hour);
}

// состояние героя в башне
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

// жизненный цикл персонажа и меню
static Player *new_game(Player *old, Clock *time, const Options *options) {
    int yes;
    if (old && (!read_number("Удалить героя? 1 — да, 0 — нет: ", 0, 1, &yes) || !yes))
        return old;
    char name[MAX_NAME_LEN];
    if (options->name) strcpy(name, options->name);
    else if (!read_line("Имя фермера: ", name, sizeof name)) return old;
    for (size_t i = 0; name[i]; ++i)
        if (iscntrl((unsigned char)name[i])) { puts("Недопустимое имя."); return old; }
    Player *p = create_player(name);
    if (!p) { puts("Не хватает памяти для героя."); return old; }
    finish_player(old);
    p->godmode = options->godmode;
    printf("Создан герой: %s.\n", name);
    time->day = START_DAY;
    time->hour = START_HOUR;
    return p;
}

static void menu(void) {
    puts("\n=== ФЕРМА ===");
    puts("1. Создать / пересоздать героя     2. Карточка и рюкзак");
    puts("3. Часы, ожидание, сон             4. Положить предмет");
    puts("5. Выбросить предмет               6. Убрать дубликаты");
    puts("7. Найти предмет                   8. Записать дневник");
    puts("9. Распаковать карту              10. Войти в башню");
    puts("S. Сохранить    L. Загрузить    P. Статистика");
    puts("0. Выйти");
}

// ===== КОНЕЦ ЛР №5 =====

// ===== НАЧАЛО ЛР №6 | Сущности, бой, опыт и поход =====

// Ролевая прогрессия, вариант 10
void gain_exp(Player *p, int amount) {
    p->exp += amount;
    // Списываем порог старого уровня. Лишний опыт остаётся у героя.
    while (p->exp >= p->level * XP_FACTOR) {
        p->exp -= p->level * XP_FACTOR;
        ++p->level;
        p->attack += ATTACK_GAIN;
        p->defense += DEFENSE_GAIN;
        p->max_hp += HP_GAIN;
        p->hp = p->max_hp;
        p->stamina = p->max_stamina;
    }
}

// Цикл похода и дневник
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
        if (!p->godmode && p->hunger < LOW_FOOD && p->hp > 0) strcat(m->event, " Голод! E — поесть.");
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

// Свойства и поиск объектов
#define GROWTH_PERCENT 25
#define TREE_HP 8
#define ROCK_HP 12
#define BEAST_HP 12
#define BEAST_ATTACK 7
#define BEAST_DEFENSE 2

// На каждом этаже прибавляем четверть базовой величины, округляя вверх.
static int scaled(int base, int floor) {
    return base + (base * GROWTH_PERCENT * (floor - 1) + PERCENT - 1) / PERCENT;
}

Entity make_entity(enum EntityType type, int x, int y, int floor) {
    Entity e = {.type = type, .x = x, .y = y, .is_alive = 1};
    switch (type) {
        case ENT_TREE:
            e.symbol = 'T';
            e.hp = scaled(TREE_HP, floor);
            e.drop_item_id = WOOD;
            break;
        case ENT_ROCK:
            e.symbol = 'R';
            e.hp = scaled(ROCK_HP, floor);
            e.drop_item_id = ROCK;
            break;
        case ENT_HEAL:
            e.symbol = '+';
            e.hp = 1;
            break;
        case ENT_MONSTER:
            e.symbol = 'M';
            e.hp = scaled(BEAST_HP, floor);
            e.attack = scaled(BEAST_ATTACK, floor);
            e.defense = scaled(BEAST_DEFENSE, floor);
            e.drop_item_id = APPLE;
            break;
        default: e.is_alive = 0;
    }
    e.max_hp = e.hp;
    return e;
}

// Возвращаем адрес элемента массива, чтобы удар менял сам объект.
Entity *entity_at(Entity *list, int count, int x, int y) {
    for (int i = 0; i < count; ++i)
        if (list[i].is_alive && list[i].x == x && list[i].y == y) return &list[i];
    return NULL;
}

void free_entities(Entity *list) {
    if (!list) return;
    char label[MAX_NAME_LEN];
    snprintf(label, sizeof label, "%p", (void *)list);
    free(list);
    printf("Память массива сущностей по адресу %s освобождена\n", label);
}

// Добыча и лечение
#define HEAL_HP 25
#define HEAL_ENERGY 10

static const char *put_drop(Player *p, int id, char names[][MAX_NAME_LEN]) {
    for (int i = 0; i < INVENTORY_SIZE; ++i) {
        if (p->inventory[i] == EMPTY) {
            p->inventory[i] = id;
            return names[id];
        }
    }
    return "Рюкзак полон!";
}

static void reward(Player *p, int xp, char *event) {
    int before = p->level;
    gain_exp(p, xp);
    size_t n = strlen(event);
    snprintf(event + n, MAX_LINE_LEN - n, " +%d опыта.%s", xp,
             before == p->level ? "" : " Новый уровень! HP и силы полны.");
}

static void harvest(Player *p, Entity *e, char names[][MAX_NAME_LEN], char *event) {
    e->hp -= p->attack;
    if (e->hp > 0) {
        snprintf(event, MAX_LINE_LEN, "%c: удар %d, прочность %d/%d.",
                 e->symbol, p->attack, e->hp, e->max_hp);
        return;
    }
    e->is_alive = 0;
    snprintf(event, MAX_LINE_LEN, "Добыча: %s", put_drop(p, e->drop_item_id, names));
    reward(p, RESOURCE_XP, event);
}

static void heal(Player *p, Entity *e, char *event) {
    int hp = p->hp, energy = p->stamina;
    p->x = e->x;
    p->y = e->y;
    p->hp += HEAL_HP;
    p->stamina += HEAL_ENERGY;
    if (p->hp > p->max_hp) p->hp = p->max_hp;
    if (p->stamina > p->max_stamina) p->stamina = p->max_stamina;
    e->is_alive = 0;
    snprintf(event, MAX_LINE_LEN, "Аптечка: +%d HP, +%d сил.", p->hp - hp, p->stamina - energy);
}

// Бой и взаимодействие
#define ACTION_COST 2
#define LOOT_CHANCE 40
#define WIN_GOLD 15

static int damage(int attack, int defense) {
    int hit = attack - defense / 2;
    return hit > 0 ? hit : 1;
}

// Один ввод — один обмен ударами. Побеждённый враг не отвечает.
static void fight(Player *p, Entity *e, char names[][MAX_NAME_LEN], char *event) {
    int hit = damage(p->attack, e->defense);
    if (!p->godmode && hit > p->stats.max_hit) p->stats.max_hit = hit;
    e->hp -= hit;
    if (e->hp <= 0) {
        e->is_alive = 0;
        p->gold += WIN_GOLD;
        const char *loot = rand() % PERCENT < LOOT_CHANCE
                         ? put_drop(p, e->drop_item_id, names) : "нет";
        snprintf(event, MAX_LINE_LEN, "Победа! Удар %d, +%d золота. Трофей: %s.",
                 hit, WIN_GOLD, loot);
        reward(p, MONSTER_XP, event);
    } else {
        int loss = p->godmode ? 0 : damage(e->attack, p->defense);
        if (loss > p->stats.max_loss) p->stats.max_loss = loss;
        p->hp -= loss;
        if (p->hp < 0) p->hp = 0;
        snprintf(event, MAX_LINE_LEN, "Удар %d. У врага %d/%d HP. Полученный урон: %d HP.",
                 hit, e->hp, e->max_hp, loss);
    }
}

void interact(Player *p, Entity *e, char names[][MAX_NAME_LEN], char *event) {
    if (!p->godmode) p->stamina -= ACTION_COST;
    if (p->stamina < 0) p->stamina = 0;
    if (e->type == ENT_HEAL) {
        hunger_step(p);
        if (p->hp > 0) heal(p, e, event);
        else snprintf(event, MAX_LINE_LEN, "Голод! До аптечки не дошли.");
    } else if (e->type == ENT_MONSTER) fight(p, e, names, event);
    else harvest(p, e, names, event);
    // В статистику идёт уничтоженный объект, даже если добыча не влезла.
    if (!e->is_alive && !p->godmode) {
        switch (e->type) {
            case ENT_TREE: ++p->stats.trees; break;
            case ENT_ROCK: ++p->stats.rocks; break;
            case ENT_HEAL: ++p->stats.heals; break;
            case ENT_MONSTER: ++p->stats.kills; break;
            default: break;
        }
    }
}

// ===== КОНЕЦ ЛР №6 =====

// ===== НАЧАЛО ЛР №7 | Статистика, сохранение и параметры запуска =====

// Учёт реального времени и итогов
int seconds_since(time_t start) {
    double elapsed = difftime(time(NULL), start);
    if (elapsed < 0) return 0;
    return elapsed > INT_MAX ? INT_MAX : (int)elapsed;
}

// В played лежит только время прошлых сессий. Просмотр статистики его не меняет.
int played_seconds(const Player *p) {
    int now = p->godmode ? 0 : seconds_since(p->session_start);
    if (now > INT_MAX - p->stats.played) return INT_MAX;
    return p->stats.played + now;
}

void show_stats(const Player *p) {
    const Stats *s = &p->stats;
    printf("\n=== Статистика: %s ===\n", p->name);
    if (p->godmode) puts("Режим отладки. Рекорды заморожены.");
    printf("Шаги: %d | Деревья: %d | Камни: %d | Аптечки: %d\n",
           s->steps, s->trees, s->rocks, s->heals);
    printf("Победы: %d | Самый высокий этаж: %d\n", s->kills, s->best_floor);
    printf("Максимальный удар: %d | Получено за удар: %d\n", s->max_hit, s->max_loss);
    if (s->best_seconds < 0) puts("Рекорд этажа: пока нет");
    else printf("Рекорд этажа: %d с\n", s->best_seconds);
    printf("Время в игре: %d с\n", played_seconds(p));
}

void finish_player(Player *p) {
    if (!p) return;
    show_stats(p);
    release(p);
}

// Текстовое сохранение на ферме
#define FORMAT "FARM-1"
#define TEMP_PATH "save.txt.tmp"

// Порядок строк совпадает с read_profile. Адреса и время начала сессии не пишем.
static int write_profile(FILE *file, const Player *p, Clock clock) {
    const Stats *s = &p->stats;
    fprintf(file, "%s\n%s\n", FORMAT, p->name);
    fprintf(file, "%d %d %d %d %d %d %d\n", p->hp, p->max_hp, p->stamina,
            p->max_stamina, p->gold, p->hunger, p->steps_in_group);
    fprintf(file, "%d %d %d %d %d %d\n", p->attack, p->defense, p->exp,
            p->level, clock.day, clock.hour);
    for (int i = 0; i < INVENTORY_SIZE; ++i)
        fprintf(file, "%d%c", p->inventory[i], i == INVENTORY_SIZE - 1 ? '\n' : ' ');
    fprintf(file, "%d %d %d %d %d %d\n", s->steps, s->trees, s->rocks, s->heals,
            s->kills, s->best_floor);
    fprintf(file, "%d %d %d %d\n", s->max_hit, s->max_loss, s->best_seconds,
            played_seconds(p));
    return !ferror(file);
}

int save_game(const Player *p, Clock clock) {
    if (p->godmode) { puts("GODMODE: сохранение отключено."); return 0; }
    // Сначала полностью записываем временный файл, затем заменяем старый.
    FILE *file = fopen(TEMP_PATH, "wx");
    if (!file) { puts("Не удалось создать " TEMP_PATH "."); return 0; }
    int ok = write_profile(file, p, clock);
    if (fclose(file)) ok = 0;
#ifdef _WIN32
    if (ok) ok = MoveFileExA(TEMP_PATH, SAVE_PATH, MOVEFILE_REPLACE_EXISTING) != 0;
#else
    if (ok) ok = rename(TEMP_PATH, SAVE_PATH) == 0;
#endif
    if (!ok) {
        remove(TEMP_PATH);
        puts("Ошибка записи. Предыдущее сохранение не изменено.");
        return 0;
    }
    puts("Герой сохранён в " SAVE_PATH ".");
    return 1;
}

// Проверка и загрузка
#define LOAD_LIMIT 1000000000
#define LEVEL_LIMIT 100000
#define FIELD_COUNT(a) (sizeof(a) / sizeof((a)[0]))

static int file_line(FILE *file, char *line, size_t capacity) {
    size_t n = 0;
    int c;
    while ((c = fgetc(file)) != EOF && c != '\n') {
        if (c == 0 || n + 1 >= capacity) return 0;
        line[n++] = (char)c;
    }
    if (n && line[n-1] == '\r') --n;
    line[n] = '\0';
    return n > 0;
}

// Адреса полей указывают на временную копию героя. Каждая строка имеет точную длину в числах.
static int numbers(FILE *file, int *fields[], size_t count) {
    char line[MAX_LINE_LEN];
    if (!file_line(file, line, sizeof line)) return 0;
    char *pos = line;
    for (size_t i = 0; i < count; ++i) {
        char *end;
        errno = 0;
        long value = strtol(pos, &end, 10);
        if (end == pos || errno || value < -1 || value > INT_MAX) return 0;
        if (*end && !isspace((unsigned char)*end)) return 0;
        *fields[i] = (int)value;
        pos = end;
    }
    return pos[strspn(pos, " \t")] == '\0';
}

static int read_profile(FILE *file, Player *p, Clock *clock) {
    char line[MAX_LINE_LEN];
    if (!file_line(file, line, sizeof line) || strcmp(line, FORMAT)) return 0;
    if (!file_line(file, line, sizeof line) || strlen(line) >= sizeof p->name ||
        !line[strspn(line, " \t")]) return 0;
    for (size_t i = 0; line[i]; ++i)
        if (iscntrl((unsigned char)line[i])) return 0;
    strcpy(p->name, line);
    Stats *s = &p->stats;
    int *body[] = {&p->hp, &p->max_hp, &p->stamina, &p->max_stamina, &p->gold,
                   &p->hunger, &p->steps_in_group};
    int *progress[] = {&p->attack, &p->defense, &p->exp, &p->level, &clock->day, &clock->hour};
    int *bag[INVENTORY_SIZE];
    for (int i = 0; i < INVENTORY_SIZE; ++i) bag[i] = &p->inventory[i];
    int *counts[] = {&s->steps, &s->trees, &s->rocks, &s->heals, &s->kills, &s->best_floor};
    int *records[] = {&s->max_hit, &s->max_loss, &s->best_seconds, &s->played};
    if (!numbers(file, body, FIELD_COUNT(body)) ||
        !numbers(file, progress, FIELD_COUNT(progress)) ||
        !numbers(file, bag, INVENTORY_SIZE) ||
        !numbers(file, counts, FIELD_COUNT(counts)) ||
        !numbers(file, records, FIELD_COUNT(records))) return 0;
    if (fgetc(file) != EOF || ferror(file)) return 0;
    for (int i = 0; i < INVENTORY_SIZE; ++i)
        if (p->inventory[i] < EMPTY || p->inventory[i] >= MAX_ITEMS) return 0;
    for (size_t i = 0; i < FIELD_COUNT(counts); ++i)
        if (*counts[i] < 0 || *counts[i] > LOAD_LIMIT) return 0;
    if (p->level < 1 || p->level > LEVEL_LIMIT) return 0;
    int gains = p->level - 1;
    return p->max_hp == START_HP + gains * HP_GAIN && p->hp > 0 && p->hp <= p->max_hp &&
           p->max_stamina == START_STAMINA && p->stamina > 0 && p->stamina <= p->max_stamina &&
           p->gold >= 0 && p->gold <= LOAD_LIMIT && p->hunger >= 0 && p->hunger <= FULL &&
           p->steps_in_group >= 0 && p->steps_in_group < STEPS_PER_COST &&
           p->attack == BASE_ATTACK + gains * ATTACK_GAIN &&
           p->defense == BASE_DEFENSE + gains * DEFENSE_GAIN &&
           p->exp >= 0 && p->exp < p->level * XP_FACTOR &&
           clock->day >= START_DAY && clock->day <= LOAD_LIMIT &&
           clock->hour >= 0 && clock->hour < HOURS_IN_DAY &&
           s->max_hit >= 0 && s->max_loss >= 0 && s->played >= 0;
}

Player *load_game(const char *path, Player *old, Clock *clock, int godmode) {
#ifdef _WIN32
    // Путь из argv уже в UTF-8. Обычный fopen может исказить кириллицу.
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, NULL, 0);
    wchar_t *wide = n ? malloc((size_t)n * sizeof *wide) : NULL;
    if (!wide) { puts("Не удалось прочитать путь."); return old; }
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide, n);
    FILE *file = _wfopen(wide, L"r");
    free(wide);
#else
    FILE *file = fopen(path, "r");
#endif
    if (!file) { printf("Не удалось открыть %s.\n", path); return old; }
    Player copy = {0};
    Clock saved = {0};
    int valid = read_profile(file, &copy, &saved);
    fclose(file);
    if (!valid) { puts("Сохранение повреждено. Загрузка отменена."); return old; }
    Player *next = malloc(sizeof *next);
    if (!next) { puts("Не хватает памяти."); return old; }
    finish_player(old);
    *next = copy;
    *clock = saved;
    next->godmode = godmode;
    next->session_start = time(NULL);
    printf("Загружен герой: %s. Уровень %d.\n", next->name, next->level);
    return next;
}

// Вариант 10. Параметры запуска
void usage(void) {
    puts("game.exe [файл] [--load файл] [--seed число] [--name имя] [--godmode] [--help]");
    puts("  файл или --load файл   загрузить сохранение (один путь)");
    puts("  --seed число           повторить карту при тех же действиях");
    puts("  --name имя             создать героя без ввода имени (с --load действует в меню 1)");
    puts("  --godmode              бесконечные HP и силы, без записи рекордов и сохранения");
    puts("  --help                 показать справку и выйти");
}

static int parse_seed(const char *text, unsigned *seed) {
    if (!isdigit((unsigned char)*text)) return 0;
    char *end;
    errno = 0;
    unsigned long value = strtoul(text, &end, 10);
    if (errno || *end || value > UINT_MAX) return 0;
    *seed = (unsigned)value;
    return 1;
}

// argv[0] — путь к программе. Для ключа со значением пропускаем ещё один аргумент.
int parse_options(int argc, char *argv[], Options *o) {
    *o = (Options){0};
    for (int i = 1; i < argc; ++i) {
        const char *arg = argv[i];
        if (!strcmp(arg, "--help")) o->help = 1;
        else if (!strcmp(arg, "--godmode")) o->godmode = 1;
        else if (!strcmp(arg, "--load") || !strcmp(arg, "--seed") || !strcmp(arg, "--name")) {
            if (++i >= argc || !argv[i][0] || argv[i][0] == '-') return 0;
            const char *value = argv[i];
            if (!strcmp(arg, "--load")) {
                if (o->path) return 0;
                o->path = value;
            } else if (!strcmp(arg, "--name")) {
                if (o->name || strlen(value) >= MAX_NAME_LEN || !value[strspn(value, " \t")]) return 0;
                for (size_t j = 0; value[j]; ++j)
                    if (iscntrl((unsigned char)value[j])) return 0;
                o->name = value;
            } else {
                if (o->has_seed || !parse_seed(value, &o->seed)) return 0;
                o->has_seed = 1;
            }
        } else {
            if (o->path || !*arg || *arg == '-') return 0;
            o->path = arg;
        }
    }
    return 1;
}

// Команды фермы и запуск
static int menu_choice(void) {
    char line[MAX_LINE_LEN];
    while (read_line("Выбор: ", line, sizeof line)) {
        char *s = line + strspn(line, " \t");
        size_t n = strlen(s);
        while (n && isspace((unsigned char)s[n - 1])) s[--n] = 0;
        if (!strcmp(s, "10")) return 10;
        if (n == 1) {
            if (isdigit((unsigned char)*s)) return *s - '0';
            int cmd = toupper((unsigned char)*s);
            if (strchr("SLP", cmd)) return cmd;
        }
        puts("Введите целое число от 0 до 10 или S, L, P.");
    }
    return 0;
}

static int run_game(int argc, char **argv) {
    Options options;
    if (!parse_options(argc, argv, &options)) {
        puts("Ошибка параметров запуска.");
        usage();
        return EXIT_FAILURE;
    }
    if (options.help) { usage(); return 0; }
    srand(options.has_seed ? options.seed : (unsigned)time(NULL));
    Player *player = NULL;
    Clock clock = {START_DAY, START_HOUR};
    char names[MAX_ITEMS][MAX_NAME_LEN];
    if (!load_items(names)) puts("Проверьте items.txt. Используется стандартный каталог.");
    if (options.godmode) puts("GODMODE: сохранение и рекорды отключены.");
    if (options.path) player = load_game(options.path, NULL, &clock, options.godmode);
    else if (options.name) player = new_game(NULL, &clock, &options);
    int choice;
    for (;;) {
        menu();
        choice = menu_choice();
        if (!choice) break;
        if (choice == 'L') {
            player = load_game(SAVE_PATH, player, &clock, options.godmode);
            continue;
        }
        if (!player && choice != 1 && choice != 9) {
            puts("Сначала создайте персонажа (1).");
            continue;
        }
        switch (choice) {
            case 1: player = new_game(player, &clock, &options); break;
            case 'P': show_stats(player); break;
            case 'S': save_game(player, clock); break;
            case 2: show_card(player, clock, names); break;
            case 3: time_menu(player, &clock); break;
            case 4: case 5: case 6: manage_bag(player, choice, names); break;
            case 7: search_bag(player, names); break;
            case 8: write_diary(player, clock, names); break;
            case 9: unpack_map_task(); break;
            case 10: start_adventure(player, &clock, names); break;
        }
    }
    finish_player(player);
    return 0;
}

int main(int argc, char *argv[]) {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    // В Windows argv может быть в системной кодировке. Переводим русские имена в UTF-8.
    int count;
    wchar_t **wide = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!wide) return EXIT_FAILURE;
    char **args = calloc((size_t)count + 1, sizeof *args);
    int i = 0;
    for (; args && i < count; ++i) {
        int n = WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, NULL, 0, NULL, NULL);
        if (!n || !(args[i] = malloc(n))) break;
        WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, args[i], n, NULL, NULL);
    }
    int result = i == count ? run_game(count, args) : EXIT_FAILURE;
    while (i > 0) free(args[--i]);
    free(args);
    LocalFree(wide);
    (void)argc;
    (void)argv;
    return result;
#else
    return run_game(argc, argv);
#endif
}

// ===== КОНЕЦ ЛР №7 =====
