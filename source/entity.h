#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"
#include "utils.h"

struct Map;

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

struct Entity *generate_entities(struct Map *m, int level_depth, int *out_count);
void free_entities(struct Entity *entities, int count);

int find_entity_at(const struct Entity *ents, int count, int x, int y);   

int entity_interact(struct Entity *ents, int count,                       
                    struct Map *m, struct Player *player,
                    int tx, int ty,
                    char item_names[MAX_ITEMS][MAX_NAME_LEN],
                    char *event, int event_size);

void entity_render(struct Map *m, const struct Entity *ents, int count);

#endif // ENTITY_H