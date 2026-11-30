#include "entity.h"
#include "map.h"
#include "player.h"
#include "utils.h"

static char entity_symbol(EntityType t) {
    switch (t) {
        case ENTITY_FOUNTAIN: return CH_FOUNTAIN;
        case ENTITY_CRYSTAL:  return CH_CRYSTAL;
        case ENTITY_ENEMY:    return CH_ENEMY;
        case ENTITY_RESOURCE: return CH_RESOURCE;
        default:              return CH_FLOOR;
    }
}

const char* fountain_effect_name(FountainEffect e) {
    switch (e) {
        case FOUNTAIN_ATK_UP:   return "+атака";
        case FOUNTAIN_DEF_UP:   return "+защита";
        case FOUNTAIN_ATK_DOWN: return "-атака";
        case FOUNTAIN_DEF_DOWN: return "-защита";
        default:                return "нет";
    }
}

int entity_at(const Entities* ents, int r, int c) {
    for (int i = 0; i < ents->count; i++) {
        if (ents->items[i].alive &&
            ents->items[i].r == r && ents->items[i].c == c) {
            return i;
        }
    }
    return -1;
}

void generate_entities(struct Map* m, Entities* ents, int floor_level) {
    ents->count = 0;

    int total = 2 + rand() % 5; /* 2–6 объектов на этаж */
    if (total > MAX_ENTITIES) total = MAX_ENTITIES;

    int placed = 0, guard = 0;
    while (placed < total && guard < total * 100) {
        guard++;
        int r = 1 + rand() % (m->rows - 2);
        int c = 1 + rand() % (m->cols - 2);

        if (m->grid[r][c] != CH_FLOOR) continue;              /* только на пол */
        if (r == m->hero_r && c == m->hero_c) continue;       /* не под героем */
        if (r == m->stairs_down_r && c == m->stairs_down_c) continue;
        if (r == m->stairs_up_r && c == m->stairs_up_c) continue;
        if (entity_at(ents, r, c) != -1) continue;            /* клетка занята */

        Entity* e = &ents->items[ents->count];
        e->r = r;
        e->c = c;
        e->alive = 1;
        e->hp = 0;
        e->power = 0;

        int roll = rand() % 10;
        if (roll < 2) {
            e->type = ENTITY_FOUNTAIN;
        } else if (roll < 4) {
            e->type = ENTITY_CRYSTAL;
        } else if (roll < 7) {
            e->type = ENTITY_ENEMY;
            e->hp = 4 + 2 * floor_level;                  /* враги крепчают с глубиной */
            e->power = 2 + floor_level / 2 + rand() % 2;
        } else {
            e->type = ENTITY_RESOURCE;
        }

        m->grid[r][c] = entity_symbol(e->type);
        ents->count++;
        placed++;
    }
}

void interact_with_entities(struct Player* p, struct Map* m, Entities* ents, int floor_level) {
    int idx = entity_at(ents, m->hero_r, m->hero_c);
    if (idx == -1) return;

    Entity* e = &ents->items[idx];

    switch (e->type) {
        case ENTITY_FOUNTAIN: {
            /* Случайный эффект до конца текущего этажа */
            FountainEffect fx = (FountainEffect)(FOUNTAIN_ATK_UP + rand() % 4);
            p->fountain_effect = fx;
            switch (fx) {
                case FOUNTAIN_ATK_UP:   p->attack_mod  += FOUNTAIN_ATTACK_BONUS;  break;
                case FOUNTAIN_DEF_UP:   p->defense_mod += FOUNTAIN_DEFENSE_BONUS; break;
                case FOUNTAIN_ATK_DOWN: p->attack_mod  -= FOUNTAIN_ATTACK_BONUS;  break;
                case FOUNTAIN_DEF_DOWN: p->defense_mod -= FOUNTAIN_DEFENSE_BONUS; break;
                default: break;
            }
            printf("Фонтан! Эффект '%s' до конца этажа. Атака: %d, Защита: %d\n",
                   fountain_effect_name(fx),
                   p->attack + p->attack_mod, p->defense + p->defense_mod);
            break;
        }

        case ENTITY_CRYSTAL: {
            /* Половина текущего HP — в обмен на перманентный рост max_hp на 10% */
            int loss = p->hp / 2;
            p->hp -= loss;
            p->max_hp += p->max_hp * CRYSTAL_MAX_HP_PERCENT / 100;
            printf("Кристалл крови выпил %d HP! Но макс. здоровье выросло на %d%%: теперь %d/%d.\n",
                   loss, CRYSTAL_MAX_HP_PERCENT, p->hp, p->max_hp);
            break;
        }

        case ENTITY_ENEMY: {
            /* Бой по раундам: атака героя против HP врага, урон врага гасится защитой */
            printf("Враг преградил путь! Бой начинается...\n");
            int round = 1;
            while (p->hp > 0) {
                e->hp -= p->attack + p->attack_mod;
                printf("  Раунд %d: %s бьёт врага. У врага осталось %d HP.\n",
                       round, p->name, e->hp > 0 ? e->hp : 0);
                if (e->hp <= 0) {
                    int reward = ENEMY_GOLD_BASE * floor_level;
                    p->gold += reward;
                    printf("  Враг повержен! Добыча: %d золота.\n", reward);
                    break;
                }
                int dmg = e->power - (p->defense + p->defense_mod);
                if (dmg < 1) dmg = 1; /* даже слабый удар проходит минимально */
                p->hp -= dmg;
                printf("  Раунд %d: враг наносит %d урона. HP: %d/%d\n",
                       round, dmg, p->hp, p->max_hp);
                round++;
            }
            if (p->hp <= 0) printf("  Враг сумел одолеть героя!\n");
            break;
        }

        case ENTITY_RESOURCE: {
            /* Добыча: случайный предмет в свободный слот или золото */
            int item_id = 1 + rand() % (MAX_ITEMS - 1);
            int slot = -1;
            for (int i = 0; i < INVENTORY_SIZE; i++) {
                if (p->inventory[i] == ITEM_EMPTY) { slot = i; break; }
            }
            if (slot != -1) {
                p->inventory[slot] = item_id;
                printf("Добыча: нашли '%s' — положили в слот %d.\n", get_item_name(item_id), slot);
            } else {
                int bonus = 2 * floor_level;
                p->gold += bonus;
                printf("Инвентарь полон — продали находку на месте: +%d золота.\n", bonus);
            }
            break;
        }

        default:
            return; /* неизвестная сущность — ничего не делаем */
    }

    /* Объект использован — исчезает с этажа (герой стоит в этой клетке) */
    e->alive = 0;
    e->type = ENTITY_NONE;
    m->grid[e->r][e->c] = CH_HERO;
}

void reset_floor_effects(struct Player* p) {
    if (p->fountain_effect != FOUNTAIN_NONE) {
        printf("Эффект фонтана '%s' сошёл — новый этаж, новые правила.\n",
               fountain_effect_name(p->fountain_effect));
    }
    p->attack_mod = 0;
    p->defense_mod = 0;
    p->fountain_effect = FOUNTAIN_NONE;
}
