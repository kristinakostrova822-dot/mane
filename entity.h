#ifndef ENTITY_H
#define ENTITY_H

#include "common.h"

struct Map;     /* предварительные объявления: полные типы подключаются в entity.c */
struct Player;

#define MAX_ENTITIES 16   /* не больше сущностей на один этаж */

/* Базовые статы героя и силы объектов */
#define HERO_BASE_ATTACK      5
#define HERO_BASE_DEFENSE     3
#define FOUNTAIN_ATTACK_BONUS  2
#define FOUNTAIN_DEFENSE_BONUS 2
#define CRYSTAL_MAX_HP_PERCENT 10
#define ENEMY_GOLD_BASE        5

typedef enum {
    ENTITY_NONE = 0,
    ENTITY_FOUNTAIN,   /* 'F' — фонтан эффектов */
    ENTITY_CRYSTAL,    /* '*' — кристалл крови */
    ENTITY_ENEMY,      /* 'E' — противник */
    ENTITY_RESOURCE    /* '$' — жила ресурсов */
} EntityType;

typedef enum {
    FOUNTAIN_NONE = 0,
    FOUNTAIN_ATK_UP,     /* +атака до конца этажа */
    FOUNTAIN_DEF_UP,     /* +защита до конца этажа */
    FOUNTAIN_ATK_DOWN,   /* -атака до конца этажа */
    FOUNTAIN_DEF_DOWN    /* -защита до конца этажа */
} FountainEffect;

typedef struct {
    EntityType type;
    int r, c;
    int alive;    /* объект ещё активен */
    int hp;       /* запас здоровья врага */
    int power;    /* сила врага */
} Entity;

typedef struct {
    Entity items[MAX_ENTITIES];
    int count;
} Entities;

const char* fountain_effect_name(FountainEffect e);
int  entity_at(const Entities* ents, int r, int c);

/* Генерация объектов этажа: рисует их символы прямо на сетке карты */
void generate_entities(struct Map* m, Entities* ents, int floor_level);

/* Взаимодействие героя с объектом в его текущей клетке */
void interact_with_entities(struct Player* p, struct Map* m, Entities* ents, int floor_level);

/* Сброс модификаторов фонтана при переходе на новый этаж */
void reset_floor_effects(struct Player* p);

#endif /* ENTITY_H */
