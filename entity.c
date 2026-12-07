#include "entity.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

/* Проставить ресурсам ID выпадающих предметов */
void init_resource_drops(Map* m) {
    for (int i = 0; i < m->resource_count; i++) {
        char cell = m->grid[m->resources[i].r][m->resources[i].c];
        m->resources[i].drop_item_id = (cell == CH_TREE) ? TREE_DROP_ID : ROCK_DROP_ID;
    }
}

/* Награда за поверженного монстра: золото и (с шансом) трофей */
static void give_battle_reward(Player* p, const Monster* mon, int* earned) {
    p->gold += mon->gold_reward;
    *earned += mon->gold_reward;
    printf("Монстр повержен! Награда: %d золота (итого за поход: %d).\n",
        mon->gold_reward, *earned);

    if (rand() % 100 < TROPHY_CHANCE_PERCENT) {
        int trophy = ITEM_WOOD + rand() % (MAX_ITEMS - 1);
        for (int i = 0; i < INVENTORY_SIZE; i++) {
            if (p->inventory[i] == ITEM_EMPTY) {
                p->inventory[i] = trophy;
                printf("С монстра выпал трофей: '%s' — в слот %d!\n",
                    g_item_names[trophy], i);
                return;
            }
        }
        printf("Инвентарь полон — трофей '%s' остался лежать в подземелье.\n",
            g_item_names[trophy]);
    }
}

/*
Пошаговый бой до победы одной из сторон.
Урон = атака бьющего - защита защищающегося / 2, но не менее 1.
Возвращает 1 — монстр повержен, 0 — герой пал (hp или выносливость на нуле).
*/
int battle_monster(Player* p, Monster* mon, int* earned) {
    printf("\n*** Стычка! Враждебное существо преграждает путь! ***\n");
    printf("Монстр: HP %d/%d, атака %d, защита %d\n",
        mon->hp, mon->max_hp, mon->attack, mon->defense);
    printf("Обмен ударами начинается!\n");

    while (1) {
        /* Удар героя */
        int hero_dmg = effective_attack(p) - mon->defense / 2;
        if (hero_dmg < 1) hero_dmg = 1;
        mon->hp -= hero_dmg;
        printf("Вы бьёте: монстру -%d HP (осталось %d/%d)\n",
            hero_dmg, mon->hp > 0 ? mon->hp : 0, mon->max_hp);

        if (mon->hp <= 0) {
            give_battle_reward(p, mon, earned);
            return 1;
        }

        /* Удар монстра */
        int mon_dmg = mon->attack - effective_defense(p) / 2;
        if (mon_dmg < 1) mon_dmg = 1;
        p->hp -= mon_dmg;
        printf("Монстр бьёт в ответ: вам -%d HP (осталось %d/%d)\n",
            mon_dmg, p->hp > 0 ? p->hp : 0, p->max_hp);

        /* Раунд боя расходует выносливость */
        p->stamina -= BATTLE_STAMINA_COST;
        printf("Раунд боя отнял %d выносливости (осталось %d).\n",
            BATTLE_STAMINA_COST, p->stamina > 0 ? p->stamina : 0);

        if (p->hp <= 0 || p->stamina <= 0) {
            return 0;
        }
    }
}

/*
Добыча ресурса: герой бьёт по дереву или камню.
Урон = атака героя (с учётом эффектов), но не менее 1.
Возвращает 1 — ресурс разрушен, 0 — ещё стоит.
*/
int mine_resource(Player* p, Resource* res, Map* m) {
    const char* kind = (res->drop_item_id == TREE_DROP_ID) ? "дерево" : "камень";

    int dmg = effective_attack(p);
    if (dmg < 1) dmg = 1;
    res->hp -= dmg;
    p->stamina -= MINING_STAMINA_COST;

    printf("Вы атакуете %s: урон по прочности %d (осталось %d/%d).\n",
        kind, dmg, res->hp > 0 ? res->hp : 0, res->max_hp);
    printf("Добыча отняла %d выносливости (осталось %d).\n",
        MINING_STAMINA_COST, p->stamina > 0 ? p->stamina : 0);

    if (res->hp > 0) {
        return 0;
    }

    /* Ресурс разрушен: исчезает с карты и роняет предмет */
    res->alive = 0;
    m->grid[res->r][res->c] = CH_FLOOR;
    printf("%s разрушен! Вы получаете предмет: '%s'.\n",
        kind, g_item_names[res->drop_item_id]);

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (p->inventory[i] == ITEM_EMPTY) {
            p->inventory[i] = res->drop_item_id;
            printf("Предмет уложен в слот %d.\n", i);
            return 1;
        }
    }
    printf("Инвентарь полон — '%s' пропало зря!\n", g_item_names[res->drop_item_id]);
    return 1;
}

/* Экстренная эвакуация: обморок, спасатели забирают половину золота */
void faint_and_evacuate(Player* p, Map* m, const char* reason, int* day, int* hour) {
    printf("\n*** %s ***\n", reason);
    printf("%s теряет сознание! Спасательная служба доставляет героя домой.\n", p->name);
    int lost = p->gold / 2;
    p->gold -= lost;
    printf("За услуги спасателей забрано %d золота. Осталось: %d.\n", lost, p->gold);
    free_map(m); /* вся динамическая память этажа и сущностей очищена */

    /* Герой просыпается дома на следующее утро */
    *day += 1;
    *hour = SLEEP_HOUR;
    p->hp = p->max_hp;
    p->stamina = p->max_stamina;
    printf("Герой очнулся дома: День %d, %02d:00. Здоровье и выносливость восстановлены.\n",
        *day, *hour);
}

void adventure_mode(Player* p, int* current_day, int* current_hour) {
    /* Допуск к походу */
    if (p->stamina <= 0) {
        printf("Выносливость на нуле — сначала отдохните (пункт 3, «Лечь спать»).\n");
        return;
    }
    if (*current_hour == CURFEW_HOUR) {
        printf("Уже %02d:00 ночи! Отправляться в поход нельзя — ложитесь спать.\n", CURFEW_HOUR);
        return;
    }

    int map_size = 5 + rand() % 26;
    Map current_map = create_dungeon_map(map_size, map_size, 1);
    init_resource_drops(&current_map);
    int running = 1;
    int earned = 0; /* золото, заработанное в этом походе */
    int final_floors = 1;

    /* Учёт для отчёта о вылазке */
    int resources_mined = 0;
    int monsters_defeated = 0;
    int end_day = *current_day;
    int end_hour = *current_hour;
    int end_floor = 1;
    const char* outcome = "поход прерван";

    printf("\n=== ПОДЗЕМЕЛЬЕ: %s спускается в темноту! ===\n", p->name);
    printf("W - вверх, A - влево, S - вниз, D - вправо\n");
    printf("Q - подняться по лестнице U и уйти домой (только стоя на U)\n");
    printf("Символы: @ - герой, # - стены, T - дерево (ресурс), R - камень (ресурс),\n");
    printf("         ~ - лёд, D - вниз, U - вверх, F - фонтан эффектов,\n");
    printf("         * - кристалл крови, M - враждебное существо\n");
    printf("Шаг на T или R = удар по ресурсу (добыча), шаг на M = бой.\n");

    while (running) {
        sync_player_coords(p, &current_map);
        print_map(&current_map);
        print_hud(p, &current_map, *current_day, *current_hour);
        printf("Выберите направление (WASDQ): ");

        char input[16];
        if (!fgets(input, sizeof(input), stdin)) break;
        char dir_char = (char)toupper((unsigned char)input[0]);

        Direction dir = DIR_NONE;
        switch (dir_char) {
        case 'W': dir = DIR_UP; break;
        case 'A': dir = DIR_LEFT; break;
        case 'S': dir = DIR_DOWN; break;
        case 'D': dir = DIR_RIGHT; break;
        case 'Q':
            if (current_map.hero_r == current_map.stairs_up_r &&
                current_map.hero_c == current_map.stairs_up_c) {
                /* Штатное возвращение: золото остаётся у героя */
                printf("Вы поднялись по лестнице и вернулись домой!\n");
                printf("Заработано за поход: %d золота. Итого: %d.\n", earned, p->gold);
                end_day = *current_day;
                end_hour = *current_hour;
                end_floor = current_map.floor_level;
                outcome = "штатный выход (вернулся домой)";
                running = 0;
            }
            else {
                printf("Нельзя уйти домой, пока вы не на лестнице вверх (U).\n");
            }
            continue;
        default:
            printf("Неверное направление. Используйте W, A, S, D или Q.\n");
            continue;
        }

        int steps = 0;
        char blocked = '\0';
        int monster_idx = -1;
        int resource_idx = -1;
        int result = move_hero_dungeon(&current_map, dir, &steps, &blocked,
            &monster_idx, &resource_idx);

        if (result == 0) {
            printf("Нельзя туда пойти — там %s.\n", tile_description(blocked));
            continue;
        }

        if (result == 7) {
            /* Добыча ресурса */
            if (resource_idx >= 0) {
                int destroyed = mine_resource(p, &current_map.resources[resource_idx], &current_map);
                if (destroyed) resources_mined++;
            }

            end_day = *current_day;
            end_hour = *current_hour;
            end_floor = current_map.floor_level;
            outcome = "поход прерван";

            /* Проверка на обморок после удара по ресурсу */
            if (p->stamina <= 0) {
                outcome = "обморок: выносливость на нуле";
                faint_and_evacuate(p, &current_map,
                    "Выносливость иссякла — герой падает без сил!",
                    current_day, current_hour);
                running = 0;
            }
            else if (*current_hour == CURFEW_HOUR) {
                outcome = "обморок: настигла ночь (02:00)";
                faint_and_evacuate(p, &current_map, "Часы пробили 02:00 — слишком поздно!",
                    current_day, current_hour);
                running = 0;
            }
            continue;
        }

        /* Расход выносливости за каждый пройденный шаг (лёд = несколько клеток) */
        int cost = steps * step_cost(p);
        p->stamina -= cost;
        if (cost > 0) {
            printf("Пройдено шагов: %d, потрачено выносливости: %d. Осталось: %d\n",
                steps, cost, p->stamina);
        }
        else {
            printf("Бодрость позволяет идти бесплатно!\n");
        }

        /* Тик эффекта и шанс получить новый */
        tick_buff(p);
        roll_buff(p);

        /* Переход на новый этаж */
        if (result == 2) {
            final_floors = current_map.floor_level + 1;
            free_map(&current_map);
            map_size = 5 + rand() % 26;
            current_map = create_dungeon_map(map_size, map_size, final_floors);
            init_resource_drops(&current_map);

            p->stamina -= FLOOR_STAMINA_COST;
            advance_hours(current_day, current_hour, 1);

            int reward = BASE_FLOOR_REWARD * final_floors;
            p->gold += reward;
            earned += reward;

            printf("\nВы спустились на этаж %d!\n", final_floors);
            printf("Награда за исследование: %d золота (итого за поход: %d).\n", reward, earned);
            printf("Переход стоит %d выносливости (осталось %d) и 1 час времени.\n",
                FLOOR_STAMINA_COST, p->stamina);

            /* Эффект фонтана действует только до конца этажа */
            reset_floor_buff(p, "при спуске на новый этаж.");
        }
        else if (result == 3) {
            printf("Вы на лестнице вверх (U). Нажмите Q, чтобы подняться домой.\n");
        }
        else if (result == 4) {
            apply_fountain_effect(p);
        }
        else if (result == 5) {
            use_blood_crystal(p);
        }
        else if (result == 6) {
            if (monster_idx >= 0) {
                Monster* mon = &current_map.monsters[monster_idx];
                int won = battle_monster(p, mon, &earned);
                if (won) {
                    mon->alive = 0;
                    current_map.under_hero = CH_FLOOR; /* монстр исчез с карты */
                    monsters_defeated++;
                }
            }
        }

        end_day = *current_day;
        end_hour = *current_hour;
        end_floor = current_map.floor_level;
        outcome = "поход прерван";

        /* Проверка на обморок: здоровье, выносливость, время */
        if (p->hp <= 0) {
            outcome = "обморок: здоровье на нуле";
            faint_and_evacuate(p, &current_map, "Здоровье на нуле!",
                current_day, current_hour);
            running = 0;
        }
        else if (p->stamina <= 0) {
            outcome = "обморок: выносливость на нуле";
            faint_and_evacuate(p, &current_map,
                "Выносливость иссякла — герой падает без сил!",
                current_day, current_hour);
            running = 0;
        }
        else if (*current_hour == CURFEW_HOUR) {
            outcome = "обморок: настигла ночь (02:00)";
            faint_and_evacuate(p, &current_map, "Часы пробили 02:00 — слишком поздно!",
                current_day, current_hour);
            running = 0;
        }
    }

    /* Карта могла быть уже освобождена при обмороке — не освобождаем дважды */
    if (current_map.grid) free_map(&current_map);

    /* Эффект фонтана не переносится за пределы подземелья */
    reset_floor_buff(p, "после возвращения домой.");

    /* Отчёт о вылазке: дозапись в diary.txt при любом завершении */
    AdventureReport rep;
    rep.day = end_day;
    rep.hour = end_hour;
    rep.floor_reached = end_floor;
    rep.resources_mined = resources_mined;
    rep.monsters_defeated = monsters_defeated;
    rep.gold_earned = earned;
    rep.outcome = outcome;
    write_adventure_report(&rep);

    printf("Приключение завершено. %s дома. Пройдено этажей: %d. Время: День %d, %02d:00\n",
        p->name, final_floors, *current_day, *current_hour);
}
