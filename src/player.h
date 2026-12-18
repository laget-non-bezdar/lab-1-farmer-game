#ifndef PLAYER_H
#define PLAYER_H
#include "utils.h"
#include <time.h>

// ===== НАЧАЛО ЛР №7 | Личное дело =====
typedef struct Stats {
    int steps, trees, rocks, heals, kills, best_floor;
    int max_hit, max_loss;
    int best_seconds; // -1 означает, что ещё не пройден ни один этаж.
    int played;
} Stats;
// ===== КОНЕЦ ЛР №7 | Личное дело =====

// ===== НАЧАЛО ЛР №5 | данные персонажа =====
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

// ===== НАЧАЛО ЛР №5 | вариант 10, рацион =====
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
// ===== КОНЕЦ ЛР №5 | вариант 10, рацион =====

Player *create_player(const char *name);
void show_card(const Player *p, Clock time, char names[][MAX_NAME_LEN]);
void manage_bag(Player *p, int choice, char names[][MAX_NAME_LEN]);
void search_bag(const Player *p, char names[][MAX_NAME_LEN]);
void write_diary(const Player *p, Clock time, char names[][MAX_NAME_LEN]);
void time_menu(Player *p, Clock *time);
void advance_hour(Player *p, Clock *time);
// ===== КОНЕЦ ЛР №5 | данные персонажа =====
#endif

