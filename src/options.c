#include "options.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <limits.h>
#include <errno.h>
#include <string.h>

// ===== НАЧАЛО ЛР №7 | Вариант 10. Параметры запуска =====
void usage(void) {
    puts("game.exe [файл] [--load файл] [--seed число] [--name имя] [--godmode] [--help]");
    puts("  файл или --load файл   загрузить сохранение (один путь)");
    puts("  --seed число           повторить карту при тех же действиях");
    puts("  --name имя             создать героя без ввода имени (с --load действует в меню 1)");
    puts("  --godmode              бесконечные HP и силы, без записи рекордов и сохранения");
    puts("  --help                 показать справку и выйти");
}

static int parse_seed(const char *text, unsigned *seed) {
    if (!isdigit((unsigned char)*text)) return 0;
    char *end;
    errno = 0;
    unsigned long value = strtoul(text, &end, 10);
    if (errno || *end || value > UINT_MAX) return 0;
    *seed = (unsigned)value;
    return 1;
}

// argv[0] — путь к программе. Для ключа со значением пропускаем ещё один аргумент.
int parse_options(int argc, char *argv[], Options *o) {
    *o = (Options){0};
    for (int i = 1; i < argc; ++i) {
        const char *arg = argv[i];
        if (!strcmp(arg, "--help")) o->help = 1;
        else if (!strcmp(arg, "--godmode")) o->godmode = 1;
        else if (!strcmp(arg, "--load") || !strcmp(arg, "--seed") || !strcmp(arg, "--name")) {
            if (++i >= argc || !argv[i][0] || argv[i][0] == '-') return 0;
            const char *value = argv[i];
            if (!strcmp(arg, "--load")) {
                if (o->path) return 0;
                o->path = value;
            } else if (!strcmp(arg, "--name")) {
                if (o->name || strlen(value) >= MAX_NAME_LEN || !value[strspn(value, " \t")]) return 0;
                for (size_t j = 0; value[j]; ++j)
                    if (iscntrl((unsigned char)value[j])) return 0;
                o->name = value;
            } else {
                if (o->has_seed || !parse_seed(value, &o->seed)) return 0;
                o->has_seed = 1;
            }
        } else {
            if (o->path || !*arg || *arg == '-') return 0;
            o->path = arg;
        }
    }
    return 1;
}
// ===== КОНЕЦ ЛР №7 | Параметры запуска =====
