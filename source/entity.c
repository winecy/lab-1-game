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