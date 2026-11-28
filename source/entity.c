#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "entity.h"
#include "map.h"

#define ENTITY_DENSITY_PCT      15
#define ENTITY_MIN_COUNT         5
#define ENTITY_GEN_GUARD_MULT   20

#define TREE_BASE_HP            20
#define ROCK_BASE_HP            30
#define MONSTER_BASE_HP         30
#define MONSTER_BASE_ATK         8
#define MONSTER_BASE_GOLD       15

#define TREE_DROP_ITEM_ID       1
#define ROCK_DROP_ITEM_ID       2
#define MONSTER_TROPHY_ITEM_ID  8

#define ENTITY_HP_MULT_NUM      5  
#define ENTITY_HP_MULT_DEN      4
#define ENTITY_ATK_MULT_NUM     6    
#define ENTITY_ATK_MULT_DEN     5
#define ENTITY_GOLD_MULT_NUM   13    
#define ENTITY_GOLD_MULT_DEN   10

#define HEAL_HP_RESTORE         25
#define HEAL_STAM_RESTORE       15
#define MONSTER_TROPHY_CHANCE   40

#define ACTION_STAMINA_COST      2    
#define EVENT_MSG_MAX          128    


static int scale_int(int base, int num, int den, int depth)
{
    long long v = base;
    for (int i = 0; i < depth; i++) {
        v = v * num / den;
        if (v > 1000000) { v = 1000000; break; }
    }
    return (int)v;
}


static enum EntityType random_type(void)
{
    int r = rand() % 100;
    if (r < 40) return ENT_TREE;
    if (r < 65) return ENT_ROCK;
    if (r < 80) return ENT_HEAL;
    return ENT_MONSTER;
}


static void fill_entity(struct Entity *e, enum EntityType t,
                        int x, int y, int depth)
{
    memset(e, 0, sizeof(*e));
    e->type = t;
    e->x = x;
    e->y = y;
    e->is_alive = 1;

    switch (t) {
    case ENT_TREE:
        e->symbol    = 'T';
        e->max_hp    = scale_int(TREE_BASE_HP, ENTITY_HP_MULT_NUM, ENTITY_HP_MULT_DEN, depth);
        e->hp        = e->max_hp;
        e->drop_item_id = TREE_DROP_ITEM_ID;
        break;
    case ENT_ROCK:
        e->symbol    = 'R';
        e->max_hp    = scale_int(ROCK_BASE_HP, ENTITY_HP_MULT_NUM, ENTITY_HP_MULT_DEN, depth);
        e->hp        = e->max_hp;
        e->drop_item_id = ROCK_DROP_ITEM_ID;
        break;
    case ENT_HEAL:
        e->symbol    = '+';
        e->max_hp    = 1;
        e->hp        = 1;
        break;
    case ENT_MONSTER:
        e->symbol    = 'M';
        e->max_hp    = scale_int(MONSTER_BASE_HP, ENTITY_HP_MULT_NUM, ENTITY_HP_MULT_DEN, depth);
        e->hp        = e->max_hp;
        e->attack    = scale_int(MONSTER_BASE_ATK, ENTITY_ATK_MULT_NUM, ENTITY_ATK_MULT_DEN, depth);
        e->defense   = depth / 2;
        e->gold_reward = scale_int(MONSTER_BASE_GOLD, ENTITY_GOLD_MULT_NUM, ENTITY_GOLD_MULT_DEN, depth);
        e->drop_item_id = MONSTER_TROPHY_ITEM_ID;
        break;
    }
}


static int find_entity_at(const struct Entity *ents, int count, int x, int y)
{
    for (int i = 0; i < count; i++)
        if (ents[i].is_alive && ents[i].x == x && ents[i].y == y)
            return i;
    return -1;
}


static int calc_damage(int attack, int defense)
{
    int dmg = attack - defense / 2;
    return dmg < 1 ? 1 : dmg;
}


struct Entity *generate_entities(struct Map *m, int level_depth, int *out_count)
{
    *out_count = 0;
    if (m == NULL) return NULL;

    int area = (m->height - 2) * (m->width - 2);
    int count = area * ENTITY_DENSITY_PCT / 100;
    if (count < ENTITY_MIN_COUNT) count = ENTITY_MIN_COUNT;

    struct Entity *ents = malloc(count * sizeof(*ents));
    if (!ents) { printf("Ошибка: не удалось выделить память под сущности!\n"); return NULL; }

    int made = 0, guard = 0, guard_max = count * ENTITY_GEN_GUARD_MULT;
    while (made < count && guard++ < guard_max) {
        int x = 1 + rand() % (m->width  - 2);
        int y = 1 + rand() % (m->height - 2);
        if (m->cells[y][x] != CELL_FLOOR) continue;
        if (x == m->campfire_x && y == m->campfire_y) continue;
        if (find_entity_at(ents, made, x, y) >= 0) continue;
        if (x == m->width / 2 && y == m->height / 2) continue;

        fill_entity(&ents[made], random_type(), x, y, level_depth);
        made++;
    }
    *out_count = made;
    printf("Сгенерировано сущностей на этаже: %d (глубина %d)\n", made, level_depth);
    return ents;
}


void free_entities(struct Entity *entities, int count)
{
    (void)count;
    if (entities == NULL) return;
    printf("Память массива сущностей по адресу %p освобождена\n", (void *)entities);
    free(entities);
}


int entity_interact(struct Entity *ents, int count,        
                    struct Map *m, struct Player *player,
                    int tx, int ty,
                    char item_names[MAX_ITEMS][MAX_NAME_LEN],
                    char *event, int event_size)