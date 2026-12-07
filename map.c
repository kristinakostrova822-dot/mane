#include "map.h"

#include <stdio.h>
#include <stdlib.h>

TileType char_to_tile(char c) {
    switch (c) {
    case CH_WALL: return TILE_WALL;
    case CH_FLOOR: return TILE_FLOOR;
    case CH_TREE: return TILE_TREE;
    case CH_ROCK: return TILE_ROCK;
    case CH_ICE: return TILE_ICE;
    case CH_HERO: return TILE_HERO;
    case CH_STAIRS_DOWN: return TILE_STAIRS_DOWN;
    case CH_STAIRS_UP: return TILE_STAIRS_UP;
    case CH_FOUNTAIN: return TILE_FOUNTAIN;
    case CH_CRYSTAL: return TILE_CRYSTAL;
    case CH_MONSTER: return TILE_MONSTER;
    default: return TILE_UNKNOWN;
    }
}

const char* tile_description(char c) {
    switch (char_to_tile(c)) {
    case TILE_WALL: return "стена";
    case TILE_TREE: return "дерево (ресурс, можно добывать ударом)";
    case TILE_ROCK: return "камень (ресурс, можно добывать ударом)";
    case TILE_ICE: return "лёд";
    case TILE_STAIRS_DOWN: return "лестница вниз";
    case TILE_STAIRS_UP: return "лестница вверх";
    case TILE_FOUNTAIN: return "фонтан эффектов";
    case TILE_CRYSTAL: return "кристалл крови";
    case TILE_MONSTER: return "враждебное существо";
    case TILE_FLOOR: return "пол";
    default: return "неизвестность";
    }
}

/* Расставить объекты (фонтаны или кристаллы) по свободным клеткам пола */
static void place_objects(Map* m, char ch, int count, int sr, int sc, int dr, int dc) {
    int placed = 0;
    int attempts = 0;
    while (placed < count && attempts < count * 100) {
        attempts++;
        int r = 1 + rand() % (m->rows - 2);
        int c = 1 + rand() % (m->cols - 2);
        if (m->grid[r][c] != CH_FLOOR) continue;
        if ((r == sr && c == sc) || (r == dr && c == dc)) continue;
        m->grid[r][c] = ch;
        placed++;
    }
}

/* Расставить враждебных существ по свободным клеткам пола */
static void place_monsters(Map* m, int count, int sr, int sc, int dr, int dc) {
    m->monster_count = 0;
    int placed = 0;
    int attempts = 0;
    while (placed < count && m->monster_count < MAX_MONSTERS && attempts < count * 100) {
        attempts++;
        int r = 1 + rand() % (m->rows - 2);
        int c = 1 + rand() % (m->cols - 2);
        if (m->grid[r][c] != CH_FLOOR) continue;
        if ((r == sr && c == sc) || (r == dr && c == dc)) continue;

        Monster* mon = &m->monsters[m->monster_count];
        mon->r = r;
        mon->c = c;
        mon->max_hp = MONSTER_BASE_HP + (m->floor_level - 1) * 5;
        mon->hp = mon->max_hp;
        mon->attack = MONSTER_BASE_ATK + (m->floor_level - 1);
        mon->defense = MONSTER_BASE_DEF + (m->floor_level - 1);
        mon->gold_reward = MONSTER_BASE_GOLD + m->floor_level * 3 + rand() % 5;
        mon->alive = 1;
        m->monster_count++;

        m->grid[r][c] = CH_MONSTER;
        placed++;
    }
}

/* Пройтись по карте и зарегистрировать деревья и камни как ресурсы */
static void collect_resources(Map* m) {
    m->resource_count = 0;
    for (int r = 1; r < m->rows - 1 && m->resource_count < MAX_RESOURCES; r++) {
        for (int c = 1; c < m->cols - 1 && m->resource_count < MAX_RESOURCES; c++) {
            char cell = m->grid[r][c];
            if (cell != CH_TREE && cell != CH_ROCK) continue;

            Resource* res = &m->resources[m->resource_count];
            res->r = r;
            res->c = c;
            /* drop_item_id проставит entity-слой: дереву и камню нужны ITEM_* */
            res->drop_item_id = (cell == CH_TREE) ? 0 : 0;
            res->max_hp = ((cell == CH_TREE) ? RESOURCE_TREE_HP : RESOURCE_ROCK_HP)
                + (m->floor_level - 1) * RESOURCE_HP_PER_FLOOR;
            res->hp = res->max_hp;
            res->alive = 1;
            m->resource_count++;
        }
    }
}

int find_resource_at(const Map* m, int r, int c) {
    for (int i = 0; i < m->resource_count; i++) {
        if (m->resources[i].alive && m->resources[i].r == r && m->resources[i].c == c) {
            return i;
        }
    }
    return -1;
}

int find_monster_at(const Map* m, int r, int c) {
    for (int i = 0; i < m->monster_count; i++) {
        if (m->monsters[i].alive && m->monsters[i].r == r && m->monsters[i].c == c) {
            return i;
        }
    }
    return -1;
}

Map create_dungeon_map(int rows, int cols, int floor_level) {
    Map m;
    m.rows = rows;
    m.cols = cols;
    m.floor_level = floor_level;
    m.under_hero = CH_FLOOR;
    m.monster_count = 0;
    m.resource_count = 0;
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
            if (rnd < 0.10) m.grid[r][c] = CH_TREE;
            else if (rnd < 0.20) m.grid[r][c] = CH_ROCK;
            else if (rnd < 0.35) m.grid[r][c] = CH_ICE;
            else m.grid[r][c] = CH_FLOOR;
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

    /* Фонтаны эффектов и кристаллы крови */
    place_objects(&m, CH_FOUNTAIN, 2, sr, sc, dr, dc);
    place_objects(&m, CH_CRYSTAL, 3, sr, sc, dr, dc);

    /* Монстры этажа */
    place_monsters(&m, MONSTERS_PER_FLOOR, sr, sc, dr, dc);

    /* Регистрируем деревья и камни как добываемые ресурсы */
    collect_resources(&m);

    /* Запоминаем, что было под героем, и ставим героя */
    m.under_hero = m.grid[m.hero_r][m.hero_c];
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

void print_hud(const Player* p, const Map* m, int day, int hour) {
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Атака: %d | Защита: %d | Этаж: %d | Время: День %d, %02d:00",
        p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold,
        effective_attack(p), effective_defense(p),
        m->floor_level, day, hour);
    if (p->buff.type != EFFECT_NONE) {
        printf(" | Эффект: %s (%d)", effect_names[p->buff.type], p->buff.remaining_steps);
    }
    if (p->floor_buff.type != EFFECT_NONE) {
        printf(" | Фонтан: %s", effect_names[p->floor_buff.type]);
    }
    printf("\n");
}

int move_hero_dungeon(Map* m, Direction dir, int* out_steps, char* out_blocked,
    int* out_monster, int* out_resource) {
    *out_steps = 0;
    *out_blocked = '\0';
    *out_monster = -1;
    *out_resource = -1;

    int dr = 0, dc = 0;
    switch (dir) {
    case DIR_UP: dr = -1; break;
    case DIR_DOWN: dr = 1; break;
    case DIR_LEFT: dc = -1; break;
    case DIR_RIGHT: dc = 1; break;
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

    /* Дерево и камень: не двигаемся, а готовим удар по ресурсу */
    if (t == TILE_TREE || t == TILE_ROCK) {
        *out_resource = find_resource_at(m, nr, nc);
        return 7;
    }

    if (t == TILE_WALL) {
        *out_blocked = target;
        return 0;
    }

    /* Освобождая старую клетку, возвращаем то, что было под героем */
    m->grid[m->hero_r][m->hero_c] = m->under_hero;

    int steps = 0;
    char stood_on = target; /* на чём герой оказался в итоге */

    if (t == TILE_ICE) {
        /* Первый шаг на лёд */
        m->hero_r = nr;
        m->hero_c = nc;
        m->under_hero = target;
        m->grid[m->hero_r][m->hero_c] = CH_HERO;
        steps++;

        /* Скольжение дальше в том же направлении */
        while (1) {
            int sr = m->hero_r + dr;
            int sc = m->hero_c + dc;

            if (sr < 0 || sr >= m->rows || sc < 0 || sc >= m->cols) {
                break;
            }

            char next = m->grid[sr][sc];
            TileType nt = char_to_tile(next);
            if (nt == TILE_WALL || nt == TILE_TREE || nt == TILE_ROCK) {
                break; /* врезались, герой остаётся перед препятствием */
            }

            /* Скольжение останавливается на монстре — бой произойдёт там */
            if (nt == TILE_MONSTER) {
                m->grid[m->hero_r][m->hero_c] = m->under_hero;
                m->hero_r = sr;
                m->hero_c = sc;
                m->under_hero = next;
                stood_on = next;
                steps++;
                m->grid[m->hero_r][m->hero_c] = CH_HERO;
                break;
            }

            m->grid[m->hero_r][m->hero_c] = m->under_hero;
            m->hero_r = sr;
            m->hero_c = sc;
            m->under_hero = next;
            stood_on = next;
            steps++;
            m->grid[m->hero_r][m->hero_c] = CH_HERO;

            if (nt != TILE_ICE) break;
        }
    }
    else {
        m->hero_r = nr;
        m->hero_c = nc;
        m->under_hero = target;
        m->grid[m->hero_r][m->hero_c] = CH_HERO;
        steps = 1;
    }

    *out_steps = steps;

    if (m->hero_r == m->stairs_down_r && m->hero_c == m->stairs_down_c) return 2;
    if (m->hero_r == m->stairs_up_r && m->hero_c == m->stairs_up_c) return 3;

    if (stood_on == CH_FOUNTAIN) {
        m->under_hero = CH_FLOOR; /* фонтан использован и исчезает */
        return 4;
    }
    if (stood_on == CH_CRYSTAL) {
        m->under_hero = CH_FLOOR; /* кристалл использован и исчезает */
        return 5;
    }
    if (stood_on == CH_MONSTER) {
        *out_monster = find_monster_at(m, m->hero_r, m->hero_c);
        return 6;
    }

    return 1;
}

/* Синхронизация координат: строка карты = y, столбец = x */
void sync_player_coords(Player* p, const Map* m) {
    p->y = m->hero_r;
    p->x = m->hero_c;
}
