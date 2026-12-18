#ifndef PLAYER_H
#define PLAYER_H
#include "utils.h"

// ===== НАЧАЛО ЛР №5 | данные персонажа =====
#define INVENTORY_SIZE 10
#define START_HP 100
#define START_STAMINA 50
enum Item { EMPTY, WOOD, ROCK, SEED, CAN, HOE, APPLE, WHEAT, MILK, COIN };

typedef struct Player {
    char name[MAX_NAME_LEN];
    int hp, max_hp;
    int stamina, max_stamina;
    int gold, x, y;
    int inventory[INVENTORY_SIZE];
} Player;

Player *create_player(const char *name);
void show_card(const Player *p, Clock time, char names[][MAX_NAME_LEN]);
void manage_bag(Player *p, int choice, char names[][MAX_NAME_LEN]);
void search_bag(const Player *p, char names[][MAX_NAME_LEN]);
void write_diary(const Player *p, Clock time, char names[][MAX_NAME_LEN]);
void time_menu(Player *p, Clock *time);
void advance_hour(Player *p, Clock *time);
// ===== КОНЕЦ ЛР №5 | данные персонажа =====
#endif

