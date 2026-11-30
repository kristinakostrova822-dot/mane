#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#ifdef _WIN32
    #include <windows.h>
    #ifndef CP_UTF8
        #define CP_UTF8 65001
    #endif
#else
    #define CP_UTF8 0
#endif

#define INVENTORY_SIZE 10
#define MAX_ITEMS 10
#define MAX_NAME_LEN 32
#define MAX_FARMER_NAME 64
#define MAX_LINE_LEN 256

#define STEP_STAMINA_COST    1   /* расход выносливости за один шаг */
#define FLOOR_STAMINA_COST   5   /* расход за переход на новый этаж */
#define BASE_FLOOR_REWARD    10  /* базовый множитель награды за этаж */
#define BUFF_CHANCE_PERCENT  5   /* шанс получить эффект за шаг */
#define BUFF_DURATION_STEPS  10  /* длительность эффекта в шагах */
#define POISON_HP_PER_STEP   2   /* урон от отравления за шаг */
#define START_MAX_HP         100
#define START_MAX_STAMINA    50
#define SLEEP_HOUR           8   /* пробуждение */
#define CURFEW_HOUR          2   /* час ночи, дальше которого нельзя ждать */

/* ID предметов */
#define ITEM_EMPTY   0
#define ITEM_WOOD    1
#define ITEM_STONE   2
#define ITEM_SEEDS   3
#define ITEM_IRON    4
#define ITEM_GOLD    5
#define ITEM_APPLE   6
#define ITEM_POTION  7
#define ITEM_ROPE    8
#define ITEM_TORCH   9

/* Символы карты */
#define CH_WALL '#'
#define CH_FLOOR '.'
#define CH_TREE 'T'
#define CH_ROCK 'R'
#define CH_ICE '~'
#define CH_HERO '@'
#define CH_STAIRS_DOWN 'D'
#define CH_STAIRS_UP 'U'
#define CH_FOUNTAIN 'F'
#define CH_CRYSTAL  '*'
#define CH_ENEMY    'E'
#define CH_RESOURCE '$'

#endif /* COMMON_H */
