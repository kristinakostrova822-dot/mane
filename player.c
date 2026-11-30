#include "player.h"
#include "map.h"

const char* effect_names[] = { "Нет", "Растяжение", "Отравление", "Бодрость" };

/* ===================== Жизненный цикл ===================== */

Player* create_player(void) {
    Player* p = (Player*)malloc(sizeof(Player));
    if (!p) {
        printf("Не хватило памяти под персонажа!\n");
        return NULL;
    }

    get_farmer_name(p->name);
    p->max_hp = START_MAX_HP;
    p->hp = START_MAX_HP;
    p->max_stamina = START_MAX_STAMINA;
    p->stamina = START_MAX_STAMINA;
    p->gold = 0;
    p->x = 0;
    p->y = 0;
    p->buff.type = EFFECT_NONE;
    p->buff.remaining_steps = 0;
    p->attack = HERO_BASE_ATTACK;
    p->defense = HERO_BASE_DEFENSE;
    p->attack_mod = 0;
    p->defense_mod = 0;
    p->fountain_effect = FOUNTAIN_NONE;

    for (int i = 0; i < INVENTORY_SIZE; i++) p->inventory[i] = ITEM_EMPTY;
    p->inventory[0] = ITEM_APPLE; /* стартовый запас: тег <ITEM> в письме покажет его */

    printf("Персонаж создан по адресу %p. Удачи, %s!\n", (void*)p, p->name);
    return p;
}

void destroy_player(Player** p) {
    if (p && *p) {
        printf("Освобождаю память персонажа по адресу %p...\n", (void*)*p);
        free(*p);
        *p = NULL;
    }
}

/* ===================== Карточка ===================== */

void print_card(const Player* p, int day, int hour) {
    printf("\n--- Карточка персонажа ---\n");
    printf("Имя:          %s\n", p->name);
    printf("Здоровье:     %d/%d\n", p->hp, p->max_hp);
    printf("Выносливость: %d/%d\n", p->stamina, p->max_stamina);
    printf("Золото:       %d\n", p->gold);
    printf("Атака:        %d (эффект %+d)\n", p->attack + p->attack_mod, p->attack_mod);
    printf("Защита:       %d (эффект %+d)\n", p->defense + p->defense_mod, p->defense_mod);
    printf("Активный эффект: %s", effect_names[p->buff.type]);
    if (p->buff.type != EFFECT_NONE) {
        printf(" (осталось шагов: %d)", p->buff.remaining_steps);
    }
    printf("\nТекущее время: День %d, %02d:00\n", day, hour);
    printf("Инвентарь:\n");
    show_inventory(p);
    printf("--------------------------\n");
}

/* ===================== Инвентарь ===================== */

void show_inventory(const Player* p) {
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        printf("Слот %d: [%d] - %s\n", i, p->inventory[i], get_item_name(p->inventory[i]));
    }
}

void menu_put_item(Player* p) {
    int slot, id;
    if (!read_int("Индекс слота (0-9): ", &slot)) { printf("Ошибка ввода!\n"); return; }
    if (slot < 0 || slot >= INVENTORY_SIZE) { printf("Индекс вне диапазона!\n"); return; }
    if (!read_int("ID предмета (0-9): ", &id)) { printf("Ошибка ввода!\n"); return; }
    if (id < 0 || id >= MAX_ITEMS) { printf("Недопустимый ID предмета!\n"); return; }
    p->inventory[slot] = id;
    printf("Предмет '%s' помещён в слот %d.\n", get_item_name(id), slot);
}

void menu_drop_item(Player* p) {
    int slot;
    if (!read_int("Индекс слота для удаления (0-9): ", &slot)) { printf("Ошибка ввода!\n"); return; }
    if (slot < 0 || slot >= INVENTORY_SIZE) { printf("Индекс вне диапазона!\n"); return; }
    p->inventory[slot] = ITEM_EMPTY;
    printf("Слот %d очищен.\n", slot);
}

void menu_clear_by_id(Player* p) {
    int id;
    if (!read_int("Введите ID предмета для удаления: ", &id)) { printf("Ошибка ввода!\n"); return; }
    if (id < 0 || id >= MAX_ITEMS || id == ITEM_EMPTY) {
        printf("Недопустимый ID или попытка удалить 'Пусто'.\n");
        return;
    }
    int cleared = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (p->inventory[i] == id) {
            p->inventory[i] = ITEM_EMPTY;
            cleared++;
        }
    }
    printf("Очищено слотов: %d\n", cleared);
}

void menu_find_item(const Player* p) {
    char search_name[MAX_NAME_LEN];
    printf("Введите название предмета для поиска: ");
    if (!fgets(search_name, sizeof(search_name), stdin)) {
        printf("Ошибка чтения.\n");
        return;
    }
    size_t len = strlen(search_name);
    if (len > 0 && search_name[len - 1] == '\n') search_name[len - 1] = '\0';

    int target_id = find_id_by_name(g_item_names, search_name);
    if (target_id == -1) {
        printf("Такого предмета нет в каталоге.\n");
        return;
    }

    int found = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (p->inventory[i] == target_id) {
            printf("Найден в слоте %d\n", i);
            found = 1;
        }
    }
    if (!found) printf("Предмет '%s' не найден в инвентаре.\n", search_name);
}

/* ===================== Эффекты и статы ===================== */

/* 5% шанс получить случайный эффект за шаг */
void roll_buff(Player* p) {
    if (rand() % 100 < BUFF_CHANCE_PERCENT) {
        StatusEffect new_effect = (StatusEffect)(EFFECT_SPRAIN + rand() % 3);
        if (p->buff.type != EFFECT_NONE && p->buff.type != new_effect) {
            printf("Старый эффект (%s) сменился новым!\n", effect_names[p->buff.type]);
        }
        p->buff.type = new_effect;
        p->buff.remaining_steps = BUFF_DURATION_STEPS;
        printf("Случилось! Вы получили эффект: %s на %d шагов.\n",
               effect_names[p->buff.type], p->buff.remaining_steps);
    }
}

/* Тик активного эффекта после шага */
void tick_buff(Player* p) {
    if (p->buff.type == EFFECT_NONE) return;

    if (p->buff.type == EFFECT_POISON) {
        p->hp -= POISON_HP_PER_STEP;
        printf("Отравление: -%d HP. Здоровье: %d/%d\n", POISON_HP_PER_STEP, p->hp, p->max_hp);
    }

    p->buff.remaining_steps--;
    if (p->buff.remaining_steps <= 0) {
        printf("Эффект '%s' закончился.\n", effect_names[p->buff.type]);
        p->buff.type = EFFECT_NONE;
        p->buff.remaining_steps = 0;
    }
}

/* Стоимость одного шага с учётом активного эффекта */
int step_cost(const Player* p) {
    switch (p->buff.type) {
        case EFFECT_VIGOR:  return 0;
        case EFFECT_SPRAIN: return STEP_STAMINA_COST * 2;
        default:            return STEP_STAMINA_COST;
    }
}

/* Экстренная эвакуация: обморок, спасатели забирают половину золота */
void faint_and_evacuate(Player* p, struct Map* m, const char* reason) {
    printf("\n*** %s ***\n", reason);
    printf("%s теряет сознание! Спасательная служба доставляет героя домой.\n", p->name);
    int lost = p->gold / 2;
    p->gold -= lost;
    printf("За услуги спасателей забрано %d золота. Осталось: %d.\n", lost, p->gold);
    reset_floor_effects(p);
    free_map(m);
}

/* ===================== Время и отдых ===================== */

void time_submenu(Player* p, int* day, int* hour) {
    int choice = -1;
    while (choice != TIME_BACK) {
        printf("\n=== Время и отдых (День %d, %02d:00) ===\n", *day, *hour);
        printf("[0] Назад\n");
        printf("[1] Посмотреть на часы\n");
        printf("[2] Пропустить время (Ждать)\n");
        printf("[3] Отдых (Лечь спать)\n");
        printf("Выберите пункт: ");

        if (!read_int("", &choice)) { choice = -1; continue; }

        switch ((TimeMenuCode)choice) {
            case TIME_BACK:
                break;

            case TIME_CLOCK:
                printf("Текущее время: День %d, %02d:00\n", *day, *hour);
                break;

            case TIME_WAIT: {
                if (!p) {
                    printf("Персонаж не создан. Сначала пункт [1].\n");
                    break;
                }
                if (*hour == CURFEW_HOUR) {
                    printf("Уже %02d:00 ночи — ждать нельзя, только спать!\n", CURFEW_HOUR);
                    break;
                }

                /* Сколько часов можно докрутить до ближайших 02:00 */
                int allowed;
                if (*hour < CURFEW_HOUR) allowed = CURFEW_HOUR - *hour;
                else allowed = (24 - *hour) + CURFEW_HOUR;

                int hours;
                if (!read_int("Сколько часов ждём? ", &hours)) {
                    printf("Ошибка ввода!\n");
                    break;
                }
                if (hours < 1) {
                    printf("Ждать можно минимум 1 час.\n");
                    break;
                }
                if (hours > allowed) {
                    printf("Ночью фермер должен спать! Через границу %02d:00 без сна нельзя (максимум %d ч).\n",
                           CURFEW_HOUR, allowed);
                    break;
                }

                advance_hours(day, hour, hours);
                printf("Прошло %d ч. Теперь: День %d, %02d:00\n", hours, *day, *hour);
                break;
            }

            case TIME_SLEEP: {
                if (!p) {
                    printf("Персонаж не создан. Сначала пункт [1].\n");
                    break;
                }
                *day += 1;
                *hour = SLEEP_HOUR;
                p->hp = p->max_hp;
                p->stamina = p->max_stamina;
                if (p->buff.type != EFFECT_NONE) {
                    printf("После сна эффект '%s' прошёл.\n", effect_names[p->buff.type]);
                    p->buff.type = EFFECT_NONE;
                    p->buff.remaining_steps = 0;
                }
                printf("Сладких снов! Наступило: День %d, %02d:00. HP и выносливость восстановлены.\n",
                       *day, *hour);
                break;
            }

            default:
                printf("Нет такого пункта.\n");
                break;
        }
    }
}
