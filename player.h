#ifndef PLAYER_H
#define PLAYER_H

#include "common.h"
#include "entity.h"   /* FountainEffect и базовые статы нужны структуре Player */
#include "utils.h"

struct Map; /* предварительное объявление: полный тип подключается в player.c */

typedef enum {
    EFFECT_NONE = 0, EFFECT_SPRAIN, EFFECT_POISON, EFFECT_VIGOR
} StatusEffect;

typedef enum {
    TIME_BACK = 0, TIME_CLOCK = 1, TIME_WAIT = 2, TIME_SLEEP = 3
} TimeMenuCode;

typedef struct {
    StatusEffect type;      /* активный эффект */
    int remaining_steps;    /* сколько шагов он ещё действует */
} Buff;

typedef struct Player {
    char name[MAX_FARMER_NAME];
    int hp;
    int max_hp;
    int stamina;
    int max_stamina;
    int gold;
    int x;                  /* координата X на карте (столбец) */
    int y;                  /* координата Y на карте (строка) */
    int inventory[INVENTORY_SIZE];
    Buff buff;
    int attack;              /* базовая атака */
    int defense;             /* базовая защита */
    int attack_mod;          /* модификатор фонтана, до конца этажа */
    int defense_mod;
    FountainEffect fountain_effect;
} Player;

extern const char* effect_names[];

/* Создание и удаление */
Player* create_player(void);
void destroy_player(Player** p);

/* Карточка персонажа */
void print_card(const Player* p, int day, int hour);

/* Инвентарь */
void show_inventory(const Player* p);
void menu_put_item(Player* p);
void menu_drop_item(Player* p);
void menu_clear_by_id(Player* p);
void menu_find_item(const Player* p);

/* Эффекты и статы */
void roll_buff(Player* p);
void tick_buff(Player* p);
int step_cost(const Player* p);
void faint_and_evacuate(Player* p, struct Map* m, const char* reason);

/* Время и отдых (подменю) */
void time_submenu(Player* p, int* day, int* hour);

#endif /* PLAYER_H */
