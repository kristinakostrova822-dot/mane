#ifndef MAP_H
#define MAP_H

#include "common.h"

struct Player; /* предварительное объявление: полный тип подключается в map.c */

typedef enum {
    DIR_NONE = 0, DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT
} Direction;

typedef enum {
    TILE_UNKNOWN = 0, TILE_WALL, TILE_FLOOR, TILE_TREE, TILE_ROCK,
    TILE_ICE, TILE_HERO, TILE_STAIRS_DOWN, TILE_STAIRS_UP
} TileType;

typedef struct Map {
    char** grid;            /* указатель на двумерный динамический массив */
    int rows;
    int cols;
    int hero_r, hero_c;
    int stairs_down_r, stairs_down_c;
    int stairs_up_r, stairs_up_c;
    int floor_level;        /* счётчик пройденных этажей */
} Map;

/* Типы клеток */
TileType char_to_tile(char c);
const char* tile_description(char c);

/* Генерация и освобождение карты */
Map create_dungeon_map(int rows, int cols, int floor_level);
void free_map(Map* m);
void print_map(const Map* m);

/* HUD над вводом хода */
void print_hud(const struct Player* p, const Map* m, int day, int hour);

/* Перемещение героя */
int move_hero_dungeon(Map* m, Direction dir, int* out_steps, char* out_blocked);
void sync_player_coords(struct Player* p, const Map* m);

/* Логика похода: движение, эффекты, сущности, награды, обмороки */
void adventure_mode(struct Player* p, int* current_day, int* current_hour);

#endif /* MAP_H */
