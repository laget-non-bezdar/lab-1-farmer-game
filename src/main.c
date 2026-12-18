#include "map.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif

// ===== НАЧАЛО ЛР №5 | жизненный цикл персонажа и меню =====
static Player *new_game(Player *old, Clock *time) {
    int yes;
    if (old && (!read_number("Удалить героя? 1 — да, 0 — нет: ", 0, 1, &yes) || !yes))
        return old;
    char name[MAX_NAME_LEN];
    if (!read_line("Имя фермера: ", name, sizeof name)) return old;
    finish_player(old);
    Player *p = create_player(name);
    if (!p) puts("Не хватает памяти для героя.");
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
    puts("0. Выйти");
}

int main(void) {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    srand((unsigned)time(NULL));
    Player *player = NULL;
    Clock clock = {START_DAY, START_HOUR};
    char names[MAX_ITEMS][MAX_NAME_LEN];
    if (!load_items(names)) puts("Проверьте items.txt. Используется стандартный каталог.");
    int choice;
    for (;;) {
        menu();
        if (!read_number("Выбор: ", 0, 10, &choice) || choice == 0) break;
        if (!player && choice != 1 && choice != 9) {
            puts("Сначала создайте персонажа (1).");
            continue;
        }
        switch (choice) {
            case 1: player = new_game(player, &clock); break;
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
// ===== КОНЕЦ ЛР №5 | жизненный цикл персонажа и меню =====
