#include "map.h"
#include "save.h"
#include "options.h"
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

// ===== НАЧАЛО ЛР №5 | жизненный цикл персонажа и меню =====
static Player *new_game(Player *old, Clock *time, const Options *options) {
    int yes;
    if (old && (!read_number("Удалить героя? 1 — да, 0 — нет: ", 0, 1, &yes) || !yes))
        return old;
    char name[MAX_NAME_LEN];
    if (options->name) strcpy(name, options->name);
    else if (!read_line("Имя фермера: ", name, sizeof name)) return old;
    for (size_t i = 0; name[i]; ++i)
        if (iscntrl((unsigned char)name[i])) { puts("Недопустимое имя."); return old; }
    Player *p = create_player(name);
    if (!p) { puts("Не хватает памяти для героя."); return old; }
    finish_player(old);
    p->godmode = options->godmode;
    printf("Создан герой: %s.\n", name);
    time->day = START_DAY;
    time->hour = START_HOUR;
    return p;
}

static void menu(void) {
    puts("\n=== ФЕРМА ===");
    puts("1. Создать / пересоздать героя     2. Карточка и рюкзак");
    puts("3. Часы, ожидание, сон             4. Положить предмет");
    puts("5. Выбросить предмет               6. Убрать дубликаты");
    puts("7. Найти предмет                   8. Записать дневник");
    puts("9. Распаковать карту              10. Войти в башню");
    puts("S. Сохранить    L. Загрузить    P. Статистика");
    puts("0. Выйти");
}

// ===== КОНЕЦ ЛР №5 | жизненный цикл персонажа и меню =====

// ===== НАЧАЛО ЛР №7 | Команды фермы и запуск =====
static int menu_choice(void) {
    char line[MAX_LINE_LEN];
    while (read_line("Выбор: ", line, sizeof line)) {
        char *s = line + strspn(line, " \t");
        size_t n = strlen(s);
        while (n && isspace((unsigned char)s[n - 1])) s[--n] = 0;
        if (!strcmp(s, "10")) return 10;
        if (n == 1) {
            if (isdigit((unsigned char)*s)) return *s - '0';
            int cmd = toupper((unsigned char)*s);
            if (strchr("SLP", cmd)) return cmd;
        }
        puts("Введите целое число от 0 до 10 или S, L, P.");
    }
    return 0;
}

static int run_game(int argc, char **argv) {
    Options options;
    if (!parse_options(argc, argv, &options)) {
        puts("Ошибка параметров запуска.");
        usage();
        return EXIT_FAILURE;
    }
    if (options.help) { usage(); return 0; }
    srand(options.has_seed ? options.seed : (unsigned)time(NULL));
    Player *player = NULL;
    Clock clock = {START_DAY, START_HOUR};
    char names[MAX_ITEMS][MAX_NAME_LEN];
    if (!load_items(names)) puts("Проверьте items.txt. Используется стандартный каталог.");
    if (options.godmode) puts("GODMODE: сохранение и рекорды отключены.");
    if (options.path) player = load_game(options.path, NULL, &clock, options.godmode);
    else if (options.name) player = new_game(NULL, &clock, &options);
    int choice;
    for (;;) {
        menu();
        choice = menu_choice();
        if (!choice) break;
        if (choice == 'L') {
            player = load_game(SAVE_PATH, player, &clock, options.godmode);
            continue;
        }
        if (!player && choice != 1 && choice != 9) {
            puts("Сначала создайте персонажа (1).");
            continue;
        }
        switch (choice) {
            case 1: player = new_game(player, &clock, &options); break;
            case 'P': show_stats(player); break;
            case 'S': save_game(player, clock); break;
            case 2: show_card(player, clock, names); break;
            case 3: time_menu(player, &clock); break;
            case 4: case 5: case 6: manage_bag(player, choice, names); break;
            case 7: search_bag(player, names); break;
            case 8: write_diary(player, clock, names); break;
            case 9: unpack_map_task(); break;
            case 10: start_adventure(player, &clock, names); break;
        }
    }
    finish_player(player);
    return 0;
}

int main(int argc, char *argv[]) {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    // В Windows argv может быть в системной кодировке. Переводим русские имена в UTF-8.
    int count;
    wchar_t **wide = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!wide) return EXIT_FAILURE;
    char **args = calloc((size_t)count + 1, sizeof *args);
    int i = 0;
    for (; args && i < count; ++i) {
        int n = WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, NULL, 0, NULL, NULL);
        if (!n || !(args[i] = malloc(n))) break;
        WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, args[i], n, NULL, NULL);
    }
    int result = i == count ? run_game(count, args) : EXIT_FAILURE;
    while (i > 0) free(args[--i]);
    free(args);
    LocalFree(wide);
    (void)argc;
    (void)argv;
    return result;
#else
    return run_game(argc, argv);
#endif
}
// ===== КОНЕЦ ЛР №7 | Команды фермы и запуск =====
