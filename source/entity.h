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
    int  drop_item_id;
    int  gold_reward;   
    int  is_alive;
};


struct Entity *generate_entities(struct Map *m, int level_depth, int *out_count);
void free_entities(struct Entity *entities, int count);


int  entity_interact(struct Entity *entities, int count,
                     struct Map *m, struct Player *player,
                     int tx, int ty,
                     char item_names[MAX_ITEMS][MAX_NAME_LEN],
                     char *last_event, int event_size);


void entity_render(struct Map *m, const struct Entity *entities, int count);

#endif