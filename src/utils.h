#ifndef UTILS_H
#define UTILS_H

// ===== НАЧАЛО ЛР №5 | общий интерфейс и часы =====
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
// ===== КОНЕЦ ЛР №5 | общий интерфейс и часы =====
#endif
