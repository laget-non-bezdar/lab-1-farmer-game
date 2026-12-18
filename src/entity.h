#ifndef ENTITY_H
#define ENTITY_H
#include "player.h"

// ===== НАЧАЛО ЛР №6 | Объекты этажа =====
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
// ===== КОНЕЦ ЛР №6 | Объекты этажа =====
#endif
