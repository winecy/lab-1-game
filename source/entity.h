#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"
#include "utils.h"

enum EntityType {
    ENT_TREE = 0,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER
};

struct Entity {
    enum EntityType type;
    char symbol;
    int  x, y;
    int  hp, max_hp;
    int  attack;
    int  defense;
    int  drop_item_id;
    int  gold_reward;
    int  is_alive;
};

enum InteractResult {
    INTERACT_OK = 0,
    INTERACT_HERO_DEAD,
    INTERACT_BLOCKED
};

#endif // ENTITY_H