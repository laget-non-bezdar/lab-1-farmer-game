#include "entity.h"
#include <stdio.h>
#include <stdlib.h>

// ===== НАЧАЛО ЛР №6 | Свойства и поиск объектов =====
#define GROWTH_PERCENT 25
#define PERCENT 100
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
// ===== КОНЕЦ ЛР №6 | Свойства и поиск объектов =====
