#define _CRT_SECURE_NO_WARNINGS
#include "player.h"
#include <stdio.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

// ===== НАЧАЛО ЛР №5 | создание героя =====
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
// ===== КОНЕЦ ЛР №5 | создание героя =====

// ===== НАЧАЛО ЛР №2 | рюкзак и дубликаты =====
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
// ===== КОНЕЦ ЛР №2 | рюкзак и дубликаты =====

// ===== НАЧАЛО ЛР №3 | поиск и дневник =====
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
// ===== КОНЕЦ ЛР №3 | поиск и дневник =====

// ===== НАЧАЛО ЛР №5 | вариант 10, питание =====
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
// ===== КОНЕЦ ЛР №5 | вариант 10, питание =====

// ===== НАЧАЛО ЛР №5 | карточка и режим дня =====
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
// ===== КОНЕЦ ЛР №5 | карточка и режим дня =====

 // ===== НАЧАЛО ЛР №6 | Ролевая прогрессия, вариант 10 =====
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
// ===== КОНЕЦ ЛР №6 | Ролевая прогрессия =====

// ===== НАЧАЛО ЛР №7 | Учёт реального времени и итогов =====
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
// ===== КОНЕЦ ЛР №7 | Учёт реального времени и итогов =====
