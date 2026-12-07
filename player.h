#ifndef PLAYER_H
#define PLAYER_H

/* --- Инвентарь и предметы --- */
#define INVENTORY_SIZE 10
#define MAX_ITEMS 10
#define MAX_NAME_LEN 32
#define MAX_FARMER_NAME 64

/* --- Стартовые характеристики и время --- */
#define START_MAX_HP 100
#define START_MAX_STAMINA 50
#define START_ATTACK 10
#define START_DEFENSE 10
#define SLEEP_HOUR 8
#define CURFEW_HOUR 2

/* --- Эффекты --- */
#define STEP_STAMINA_COST 1
#define BUFF_CHANCE_PERCENT 5
#define BUFF_DURATION_STEPS 10
#define POISON_HP_PER_STEP 2
#define ATK_DEF_BUFF_PERCENT 30

/* --- ID предметов --- */
#define ITEM_EMPTY 0
#define ITEM_WOOD 1
#define ITEM_STONE 2
#define ITEM_SEEDS 3
#define ITEM_IRON 4
#define ITEM_GOLD 5
#define ITEM_APPLE 6
#define ITEM_POTION 7
#define ITEM_ROPE 8
#define ITEM_TORCH 9

typedef enum {
    EFFECT_NONE = 0, EFFECT_SPRAIN, EFFECT_POISON, EFFECT_VIGOR,
    EFFECT_ATK_UP, EFFECT_ATK_DOWN, EFFECT_DEF_UP, EFFECT_DEF_DOWN
} StatusEffect;

typedef struct {
    StatusEffect type;
    int remaining_steps;
} Buff;

typedef struct {
    char name[MAX_FARMER_NAME];
    int hp;
    int max_hp;
    int stamina;
    int max_stamina;
    int gold;
    int attack;
    int defense;
    int x;
    int y;
    int inventory[INVENTORY_SIZE];
    Buff buff;
    Buff floor_buff;
} Player;

/* Каталог предметов и названия эффектов (определены в player.c) */
extern char g_item_names[MAX_ITEMS][MAX_NAME_LEN];
extern const char* effect_names[];

Player* create_player(void);
void destroy_player(Player** p);
void print_card(const Player* p, int day, int hour);

/* Эффективные статы с учётом эффекта фонтана */
int effective_attack(const Player* p);
int effective_defense(const Player* p);

/* Эффекты: фонтан, кристалл, тики и стоимость шага */
void apply_fountain_effect(Player* p);
void use_blood_crystal(Player* p);
void reset_floor_buff(Player* p, const char* when);
void roll_buff(Player* p);
void tick_buff(Player* p);
int step_cost(const Player* p);

#endif /* PLAYER_H */
