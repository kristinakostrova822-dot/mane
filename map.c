#include "map.h"
#include "player.h"
#include "entity.h"
#include "utils.h"

/* ===================== Типы клеток ===================== */

TileType char_to_tile(char c) {
    switch (c) {
        case CH_WALL:        return TILE_WALL;
        case CH_FLOOR:       return TILE_FLOOR;
        case CH_TREE:        return TILE_TREE;
        case CH_ROCK:        return TILE_ROCK;
        case CH_ICE:         return TILE_ICE;
        case CH_HERO:        return TILE_HERO;
        case CH_STAIRS_DOWN: return TILE_STAIRS_DOWN;
        case CH_STAIRS_UP:   return TILE_STAIRS_UP;
        default:             return TILE_UNKNOWN;
    }
}

const char* tile_description(char c) {
    switch (char_to_tile(c)) {
        case TILE_WALL:        return "стена";
        case TILE_TREE:        return "дерево";
        case TILE_ROCK:        return "камень";
        case TILE_ICE:         return "лёд";
        case TILE_STAIRS_DOWN: return "лестница вниз";
        case TILE_STAIRS_UP:   return "лестница вверх";
        case TILE_FLOOR:       return "пол";
        default:               return "неизвестность";
    }
}

/* ===================== Генерация карты ===================== */

Map create_dungeon_map(int rows, int cols, int floor_level) {
    Map m;
    m.rows = rows;
    m.cols = cols;
    m.floor_level = floor_level;
    m.grid = (char**)malloc(rows * sizeof(char*));
    for (int r = 0; r < rows; r++) {
        m.grid[r] = (char*)malloc(cols * sizeof(char));
    }

    /* Периметр — стены */
    for (int c = 0; c < cols; c++) {
        m.grid[0][c] = CH_WALL;
        m.grid[rows - 1][c] = CH_WALL;
    }
    for (int r = 1; r < rows - 1; r++) {
        m.grid[r][0] = CH_WALL;
        m.grid[r][cols - 1] = CH_WALL;
    }

    /* Внутренность: пол, препятствия, лёд */
    for (int r = 1; r < rows - 1; r++) {
        for (int c = 1; c < cols - 1; c++) {
            double rnd = (double)rand() / RAND_MAX;
            if (rnd < 0.10)      m.grid[r][c] = CH_TREE;
            else if (rnd < 0.20) m.grid[r][c] = CH_ROCK;
            else if (rnd < 0.35) m.grid[r][c] = CH_ICE;
            else                 m.grid[r][c] = CH_FLOOR;
        }
    }

    /* Точка старта: случайная свободная клетка */
    int sr, sc;
    do {
        sr = 1 + rand() % (rows - 2);
        sc = 1 + rand() % (cols - 2);
    } while (m.grid[sr][sc] != CH_FLOOR && m.grid[sr][sc] != CH_ICE);

    m.hero_r = sr;
    m.hero_c = sc;

    /* Лестница вниз D: в любой свободной клетке кроме старта */
    int dr, dc;
    do {
        dr = 1 + rand() % (rows - 2);
        dc = 1 + rand() % (cols - 2);
    } while ((dr == sr && dc == sc) ||
             char_to_tile(m.grid[dr][dc]) == TILE_WALL ||
             char_to_tile(m.grid[dr][dc]) == TILE_TREE ||
             char_to_tile(m.grid[dr][dc]) == TILE_ROCK);
    m.stairs_down_r = dr;
    m.stairs_down_c = dc;
    m.grid[dr][dc] = CH_STAIRS_DOWN;

    /* Лестница вверх U: рядом со стартом (одна из 4 соседних клеток) */
    int ur = -1, uc = -1;
    int candidates[4][2] = { {-1,0},{1,0},{0,-1},{0,1} };
    int tried = 0;
    while (tried < 4) {
        int idx = rand() % 4;
        ur = sr + candidates[idx][0];
        uc = sc + candidates[idx][1];
        if (ur >= 1 && ur <= rows - 2 && uc >= 1 && uc <= cols - 2) {
            TileType t = char_to_tile(m.grid[ur][uc]);
            if (t != TILE_WALL && t != TILE_TREE && t != TILE_ROCK) break;
        }
        tried++;
    }
    /* Если рядом не получилось — где-то в свободной клетке */
    if (ur == -1 || uc == -1) {
        do {
            ur = 1 + rand() % (rows - 2);
            uc = 1 + rand() % (cols - 2);
        } while ((ur == sr && uc == sc) || (ur == dr && uc == dc) ||
                 char_to_tile(m.grid[ur][uc]) == TILE_WALL ||
                 char_to_tile(m.grid[ur][uc]) == TILE_TREE ||
                 char_to_tile(m.grid[ur][uc]) == TILE_ROCK);
    }
    m.stairs_up_r = ur;
    m.stairs_up_c = uc;
    m.grid[ur][uc] = CH_STAIRS_UP;

    m.grid[m.hero_r][m.hero_c] = CH_HERO;

    return m;
}

void free_map(Map* m) {
    if (!m->grid) return;
    for (int r = 0; r < m->rows; r++) free(m->grid[r]);
    free(m->grid);
    m->grid = NULL;
    m->rows = m->cols = 0;
}

void print_map(const Map* m) {
    for (int r = 0; r < m->rows; r++) {
        for (int c = 0; c < m->cols; c++) putchar(m->grid[r][c]);
        putchar('\n');
    }
}

/* HUD: строка состояния над вводом хода */
void print_hud(const struct Player* p, const Map* m, int day, int hour) {
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Атака: %d | Защита: %d | Этаж: %d | Время: День %d, %02d:00",
           p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold,
           p->attack + p->attack_mod, p->defense + p->defense_mod,
           m->floor_level, day, hour);
    if (p->buff.type != EFFECT_NONE) {
        printf(" | Эффект: %s (%d)", effect_names[p->buff.type], p->buff.remaining_steps);
    }
    printf("\n");
}

/* ===================== Перемещение ===================== */

/*
   Возвращает:
   0 — нельзя пойти (в out_blocked — символ клетки-препятствия, либо '\0' для границы)
   1 — обычный успешный ход (в out_steps — сколько клеток пройдено, включая лёд)
   2 — ход на лестницу вниз (переход на новый этаж)
   3 — ход на лестницу вверх
*/
int move_hero_dungeon(Map* m, Direction dir, int* out_steps, char* out_blocked) {
    *out_steps = 0;
    *out_blocked = '\0';

    int dr = 0, dc = 0;
    switch (dir) {
        case DIR_UP:    dr = -1; break;
        case DIR_DOWN:  dr =  1; break;
        case DIR_LEFT:  dc = -1; break;
        case DIR_RIGHT: dc =  1; break;
        default: return 0;
    }

    int nr = m->hero_r + dr;
    int nc = m->hero_c + dc;

    if (nr < 0 || nr >= m->rows || nc < 0 || nc >= m->cols) {
        *out_blocked = CH_WALL; /* граница карты ведёт себя как стена */
        return 0;
    }

    char target = m->grid[nr][nc];
    TileType t = char_to_tile(target);

    if (t == TILE_WALL || t == TILE_TREE || t == TILE_ROCK) {
        *out_blocked = target;
        return 0;
    }

    m->grid[m->hero_r][m->hero_c] = CH_FLOOR;

    int steps = 0;

    if (t == TILE_ICE) {
        /* Первый шаг на лёд */
        m->hero_r = nr;
        m->hero_c = nc;
        m->grid[m->hero_r][m->hero_c] = CH_HERO;
        steps++;

        /* Скольжение дальше в том же направлении */
        while (1) {
            int sr = m->hero_r + dr;
            int sc = m->hero_c + dc;

            if (sr < 0 || sr >= m->rows || sc < 0 || sc >= m->cols) {
                *out_steps = steps;
                return 1;
            }

            char next = m->grid[sr][sc];
            TileType nt = char_to_tile(next);
            if (nt == TILE_WALL || nt == TILE_TREE || nt == TILE_ROCK) {
                *out_steps = steps; /* врезались, герой остаётся перед препятствием */
                return 1;
            }

            m->grid[m->hero_r][m->hero_c] = CH_FLOOR;
            m->hero_r = sr;
            m->hero_c = sc;
            steps++;
            m->grid[m->hero_r][m->hero_c] = CH_HERO;

            if (nt != TILE_ICE) break;
        }
    } else {
        m->hero_r = nr;
        m->hero_c = nc;
        m->grid[m->hero_r][m->hero_c] = CH_HERO;
        steps = 1;
    }

    *out_steps = steps;

    if (m->hero_r == m->stairs_down_r && m->hero_c == m->stairs_down_c) return 2;
    if (m->hero_r == m->stairs_up_r && m->hero_c == m->stairs_up_c) return 3;

    return 1;
}

/* Синхронизация координат: строка карты = y, столбец = x */
void sync_player_coords(struct Player* p, const Map* m) {
    p->y = m->hero_r;
    p->x = m->hero_c;
}

/* ===================== Приключение ===================== */

void adventure_mode(struct Player* p, int* current_day, int* current_hour) {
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
    Entities ents;
    generate_entities(&current_map, &ents, current_map.floor_level);

    int running = 1;
    int earned = 0;   /* золото, заработанное в этом походе */
    int final_floors = 1;

    printf("\n=== ПОДЗЕМЕЛЬЕ: %s спускается в темноту! ===\n", p->name);
    printf("W - вверх, A - влево, S - вниз, D - вправо\n");
    printf("Q - подняться по лестнице U и уйти домой (только стоя на U)\n");
    printf("Символы: @ - герой, # - стены, T - деревья, R - камни, ~ - лёд,\n");
    printf("         D - вниз, U - вверх, F - фонтан эффектов, * - кристалл крови,\n");
    printf("         E - враг, $ - жила ресурсов\n");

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
                    reset_floor_effects(p);
                    running = 0;
                } else {
                    printf("Нельзя уйти домой, пока вы не на лестнице вверх (U).\n");
                }
                continue;
            default:
                printf("Неверное направление. Используйте W, A, S, D или Q.\n");
                continue;
        }

        int steps = 0;
        char blocked = '\0';
        int result = move_hero_dungeon(&current_map, dir, &steps, &blocked);

        if (result == 0) {
            printf("Нельзя туда пойти — там %s.\n", tile_description(blocked));
            continue;
        }

        /* Расход выносливости за каждый пройденный шаг (лёд = несколько клеток) */
        int cost = steps * step_cost(p);
        p->stamina -= cost;
        if (cost > 0) {
            printf("Пройдено шагов: %d, потрачено выносливости: %d. Осталось: %d\n",
                   steps, cost, p->stamina);
        } else {
            printf("Бодрость позволяет идти бесплатно!\n");
        }

        /* Тик эффекта: отравление бьёт, счётчик шагов уменьшается */
        tick_buff(p);

        /* Шанс получить новый эффект */
        roll_buff(p);

        /* Сущности реагируют только на клетку, где герой остановился */
        interact_with_entities(p, &current_map, &ents, current_map.floor_level);

        /* Переход на новый этаж */
        if (result == 2) {
            final_floors = current_map.floor_level + 1;
            free_map(&current_map);
            map_size = 5 + rand() % 26;
            current_map = create_dungeon_map(map_size, map_size, final_floors);

            /* Эффекты фонтана действуют только до конца этажа */
            reset_floor_effects(p);
            generate_entities(&current_map, &ents, final_floors);

            p->stamina -= FLOOR_STAMINA_COST;
            advance_hours(current_day, current_hour, 1);

            int reward = BASE_FLOOR_REWARD * final_floors;
            p->gold += reward;
            earned += reward;

            printf("\nВы спустились на этаж %d!\n", final_floors);
            printf("Награда за исследование: %d золота (итого за поход: %d).\n", reward, earned);
            printf("Переход стоит %d выносливости (осталось %d) и 1 час времени.\n",
                   FLOOR_STAMINA_COST, p->stamina);
        }
        else if (result == 3) {
            printf("Вы на лестнице вверх (U). Нажмите Q, чтобы подняться домой.\n");
        }

        /* Проверка на обморок: здоровье, выносливость, время */
        if (p->hp <= 0) {
            faint_and_evacuate(p, &current_map, "Здоровье на нуле!");
            running = 0;
        } else if (p->stamina <= 0) {
            faint_and_evacuate(p, &current_map, "Выносливость иссякла — герой падает без сил!");
            running = 0;
        } else if (*current_hour == CURFEW_HOUR) {
            faint_and_evacuate(p, &current_map, "Часы пробили 02:00 — слишком поздно!");
            running = 0;
        }
    }

    /* Карта могла быть уже освобождена при обмороке — не освобождаем дважды */
    if (current_map.grid) free_map(&current_map);

    printf("Приключение завершено. %s дома. Пройдено этажей: %d. Время: День %d, %02d:00\n",
           p->name, final_floors, *current_day, *current_hour);
}
