#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "entity.h"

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