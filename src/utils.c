#define _CRT_SECURE_NO_WARNINGS
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

// ===== НАЧАЛО ЛР №5 | проверка ввода и освобождение памяти =====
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

// ===== КОНЕЦ ЛР №5 | проверка ввода и освобождение памяти =====

// ===== НАЧАЛО ЛР №3 | каталог и распаковка =====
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
// ===== КОНЕЦ ЛР №3 | каталог и распаковка =====
