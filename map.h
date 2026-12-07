#ifndef MAP_H
#define MAP_H

#include "player.h"

/* --- Монстры на этаже --- */
#define MAX_MONSTERS 8
#define MONSTERS_PER_FLOOR 3
#define MONSTER_BASE_HP 20
#define MONSTER_BASE_ATK 5
#define MONSTER_BASE_DEF 3
#define MONSTER_BASE_GOLD 8

/* --- Ресурсы на этаже --- */
#define MAX_RESOURCES 200
#define RESOURCE_TREE_HP 20
#define RESOURCE_ROCK_HP 30
#define RESOURCE_HP_PER_FLOOR 5

/* --- Символы карты --- */
#define CH_WALL '#'
#define CH_FLOOR '.'
#define CH_TREE 'T'
#define CH_ROCK 'R'
#define CH_ICE '~'
#define CH_HERO '@'
#define CH_STAIRS_DOWN 'D'
#define CH_STAIRS_UP 'U'
#define CH_FOUNTAIN 'F'
#define CH_CRYSTAL '*'
#define CH_MONSTER 'M'

typedef enum {
    DIR_NONE = 0, DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT
} Direction;

typedef enum {
    TILE_UNKNOWN = 0, TILE_WALL, TILE_FLOOR, TILE_TREE, TILE_ROCK,
    TILE_ICE, TILE_HERO, TILE_STAIRS_DOWN, TILE_STAIRS_UP,
    TILE_FOUNTAIN, TILE_CRYSTAL, TILE_MONSTER
} TileType;

typedef struct {
    int r, c;
    int hp, max_hp;
    int attack;
    int defense;
    int gold_reward;
    int alive;
} Monster;

typedef struct {
    int r, c;
    int hp, max_hp;
    int drop_item_id;
    int alive;
} Resource;

typedef struct {
    char** grid;
    int rows;
    int cols;
    int hero_r, hero_c;
    int stairs_down_r, stairs_down_c;
    int stairs_up_r, stairs_up_c;
    int floor_level;
    char under_hero;
    Monster monsters[MAX_MONSTERS];
    int monster_count;
    Resource resources[MAX_RESOURCES];
    int resource_count;
} Map;

TileType char_to_tile(char c);
const char* tile_description(char c);

Map create_dungeon_map(int rows, int cols, int floor_level);
void free_map(Map* m);
void print_map(const Map* m);
void print_hud(const Player* p, const Map* m, int day, int hour);

int move_hero_dungeon(Map* m, Direction dir, int* out_steps, char* out_blocked,
    int* out_monster, int* out_resource);
void sync_player_coords(Player* p, const Map* m);

/* Поиск живых сущностей на клетке (-1, если нет) */
int find_resource_at(const Map* m, int r, int c);
int find_monster_at(const Map* m, int r, int c);

#endif /* MAP_H */
