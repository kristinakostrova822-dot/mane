#include "player.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char* default_names[MAX_ITEMS] = {
    "Пусто", "Дерево", "Камень", "Семена", "Железо",
    "Золото", "Яблоко", "Зелье", "Верёвка", "Факел"
};

char g_item_names[MAX_ITEMS][MAX_NAME_LEN];

const char* effect_names[] = {
    "Нет", "Растяжение", "Отравление", "Бодрость",
    "Атака усилена", "Атака ослаблена",
    "Защита усилена", "Защита ослаблена"
};

Player* create_player(void) {
    Player* p = (Player*)malloc(sizeof(Player));
    if (!p) {
        printf("Не хватило памяти под персонажа!\n");
        return NULL;
    }

    get_farmer_name(p->name);
    p->max_hp = START_MAX_HP;
    p->hp = START_MAX_HP;
    p->max_stamina = START_MAX_STAMINA;
    p->stamina = START_MAX_STAMINA;
    p->gold = 0;
    p->attack = START_ATTACK;
    p->defense = START_DEFENSE;
    p->x = 0;
    p->y = 0;
    p->buff.type = EFFECT_NONE;
    p->buff.remaining_steps = 0;
    p->floor_buff.type = EFFECT_NONE;
    p->floor_buff.remaining_steps = 0;

    for (int i = 0; i < INVENTORY_SIZE; i++) p->inventory[i] = ITEM_EMPTY;
    p->inventory[0] = ITEM_APPLE;

    printf("Персонаж создан по адресу %p. Удачи, %s!\n", (void*)p, p->name);
    return p;
}

void destroy_player(Player** p) {
    if (p && *p) {
        printf("Освобождаю память персонажа по адресу %p...\n", (void*)*p);
        free(*p);
        *p = NULL;
    }
}

void print_card(const Player* p, int day, int hour) {
    printf("\n--- Карточка персонажа ---\n");
    printf("Имя: %s\n", p->name);
    printf("Здоровье: %d/%d\n", p->hp, p->max_hp);
    printf("Выносливость: %d/%d\n", p->stamina, p->max_stamina);
    printf("Золото: %d\n", p->gold);
    printf("Атака: %d | Защита: %d\n", p->attack, p->defense);
    printf("Активный эффект: %s", effect_names[p->buff.type]);
    if (p->buff.type != EFFECT_NONE) {
        printf(" (осталось шагов: %d)", p->buff.remaining_steps);
    }
    printf("\nТекущее время: День %d, %02d:00\n", day, hour);
    printf("Инвентарь:\n");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        printf(" Слот %d: [%d] - %s\n", i, p->inventory[i], g_item_names[p->inventory[i]]);
    }
    printf("--------------------------\n");
}

int effective_attack(const Player* p) {
    switch (p->floor_buff.type) {
    case EFFECT_ATK_UP: return p->attack + p->attack * ATK_DEF_BUFF_PERCENT / 100;
    case EFFECT_ATK_DOWN: return p->attack - p->attack * ATK_DEF_BUFF_PERCENT / 100;
    default: return p->attack;
    }
}

int effective_defense(const Player* p) {
    switch (p->floor_buff.type) {
    case EFFECT_DEF_UP: return p->defense + p->defense * ATK_DEF_BUFF_PERCENT / 100;
    case EFFECT_DEF_DOWN: return p->defense - p->defense * ATK_DEF_BUFF_PERCENT / 100;
    default: return p->defense;
    }
}

void apply_fountain_effect(Player* p) {
    StatusEffect fx = (StatusEffect)(EFFECT_ATK_UP + rand() % 4);
    if (p->floor_buff.type != EFFECT_NONE && p->floor_buff.type != fx) {
        printf("Прежний эффект фонтана сменился новым!\n");
    }
    p->floor_buff.type = fx;
    p->floor_buff.remaining_steps = -1; /* маркер: действует до конца этажа */
    printf("Фонтан брызнул магией! Эффект '%s' — до конца текущего этажа.\n",
        effect_names[fx]);
    printf("Атака: %d, Защита: %d\n", effective_attack(p), effective_defense(p));
}

void use_blood_crystal(Player* p) {
    int drain = p->hp / 2;
    p->hp -= drain;

    int gain = p->max_hp / 10; /* +10% */
    if (gain < 1) gain = 1;
    p->max_hp += gain;

    printf("Кристалл крови впитывает %d HP! Здоровье: %d/%d.\n", drain, p->hp, p->max_hp);
    printf("Зато максимальное здоровье навсегда выросло: +%d (теперь %d).\n", gain, p->max_hp);
}

void reset_floor_buff(Player* p, const char* when) {
    if (p->floor_buff.type != EFFECT_NONE) {
        printf("Эффект фонтана '%s' рассеялся %s\n", effect_names[p->floor_buff.type], when);
        p->floor_buff.type = EFFECT_NONE;
        p->floor_buff.remaining_steps = 0;
    }
}

void roll_buff(Player* p) {
    if (rand() % 100 < BUFF_CHANCE_PERCENT) {
        StatusEffect new_effect = (StatusEffect)(EFFECT_SPRAIN + rand() % 3);
        if (p->buff.type != EFFECT_NONE && p->buff.type != new_effect) {
            printf("Старый эффект (%s) сменился новым!\n", effect_names[p->buff.type]);
        }
        p->buff.type = new_effect;
        p->buff.remaining_steps = BUFF_DURATION_STEPS;
        printf("Случилось! Вы получили эффект: %s на %d шагов.\n",
            effect_names[p->buff.type], p->buff.remaining_steps);
    }
}

void tick_buff(Player* p) {
    if (p->buff.type == EFFECT_NONE) return;

    if (p->buff.type == EFFECT_POISON) {
        p->hp -= POISON_HP_PER_STEP;
        printf("Отравление: -%d HP. Здоровье: %d/%d\n", POISON_HP_PER_STEP, p->hp, p->max_hp);
    }

    p->buff.remaining_steps--;
    if (p->buff.remaining_steps <= 0) {
        printf("Эффект '%s' закончился.\n", effect_names[p->buff.type]);
        p->buff.type = EFFECT_NONE;
        p->buff.remaining_steps = 0;
    }
}

int step_cost(const Player* p) {
    switch (p->buff.type) {
    case EFFECT_VIGOR: return 0;
    case EFFECT_SPRAIN: return STEP_STAMINA_COST * 2;
    default: return STEP_STAMINA_COST;
    }
}

