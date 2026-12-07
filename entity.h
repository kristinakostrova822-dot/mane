#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"
#include "map.h"

/* --- Бой --- */
#define BATTLE_STAMINA_COST 2
#define TROPHY_CHANCE_PERCENT 30

/* --- Добыча --- */
#define MINING_STAMINA_COST 1
#define TREE_DROP_ID ITEM_WOOD
#define ROCK_DROP_ID ITEM_STONE

/* --- Награды за поход --- */
#define FLOOR_STAMINA_COST 5
#define BASE_FLOOR_REWARD 10

/* Сводка по походу: заполняется в adventure_mode, уходит в diary.txt */
typedef struct {
    int day;               /* день, когда поход закончился */
    int hour;              /* час, когда поход закончился */
    int floor_reached;     /* максимальный достигнутый этаж */
    int resources_mined;   /* добыто ресурсов */
    int monsters_defeated; /* побеждено монстров */
    int gold_earned;       /* заработано золота за поход */
    const char* outcome;   /* чем закончился поход */
} AdventureReport;

/* Проставить ресурсам, что они роняют (дерево -> Дерево, камень -> Камень) */
void init_resource_drops(Map* m);

int battle_monster(Player* p, Monster* mon, int* earned);
int mine_resource(Player* p, Resource* res, Map* m);
void faint_and_evacuate(Player* p, Map* m, const char* reason, int* day, int* hour);

void adventure_mode(Player* p, int* current_day, int* current_hour);

#endif /* ENTITY_H */
