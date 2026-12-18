#define _CRT_SECURE_NO_WARNINGS
#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <ctype.h>
#ifdef _WIN32
#include <windows.h>
#endif

// ===== НАЧАЛО ЛР №7 | Текстовое сохранение на ферме =====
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
// ===== КОНЕЦ ЛР №7 | Текстовое сохранение =====
