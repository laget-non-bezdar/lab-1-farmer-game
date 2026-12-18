#include "entity.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// ===== НАЧАЛО ЛР №6 | Свойства и поиск объектов =====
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
// ===== КОНЕЦ ЛР №6 | Свойства и поиск объектов =====

// ===== НАЧАЛО ЛР №6 | Добыча и лечение =====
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
// ===== КОНЕЦ ЛР №6 | Добыча и лечение =====

// ===== НАЧАЛО ЛР №6 | Бой и взаимодействие =====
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
// ===== КОНЕЦ ЛР №6 | Бой и взаимодействие =====
