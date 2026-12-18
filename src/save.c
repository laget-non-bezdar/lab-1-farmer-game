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

// ===== НАЧАЛО ЛР №7 | Проверка и загрузка =====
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
// ===== КОНЕЦ ЛР №7 | Проверка и загрузка =====
