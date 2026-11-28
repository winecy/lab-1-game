#ifndef ENTITY_H
#define ENTITY_H

#include "player.h"
#include "utils.h"

struct Map;

// ---- константы генерации ----
#define ENTITY_DENSITY_PCT      15
#define ENTITY_MIN_COUNT         5
#define ENTITY_GEN_GUARD_MULT   20

#define TREE_BASE_HP            20
#define ROCK_BASE_HP            30
#define HEAL_HP_RESTORE         25
#define HEAL_STAM_RESTORE       15

#define MONSTER_BASE_HP         30
#define MONSTER_BASE_ATK         8
#define MONSTER_BASE_GOLD       15
#define MONSTER_TROPHY_CHANCE   40

#define ENT_BASE_HP             60
#define ENT_BASE_ATK            12
#define ENT_BASE_DEF            10

#define ENTITY_HP_MULT_NUM      5
#define ENTITY_HP_MULT_DEN      4
#define ENTITY_ATK_MULT_NUM     6
#define ENTITY_ATK_MULT_DEN     5
#define ENTITY_GOLD_MULT_NUM   13
#define ENTITY_GOLD_MULT_DEN   10

#define TREE_DROP_ITEM_ID       1
#define ROCK_DROP_ITEM_ID       2
#define MONSTER_TROPHY_ITEM_ID  8

#define ACTION_STAMINA_COST      2
#define EVENT_MSG_MAX          128

// ---- типы ----
enum EntityType {
    ENT_TREE = 0,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER,
    ENT_ENT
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

enum KillType {
    KILL_NONE = 0,
    KILL_TREE,
    KILL_ROCK,
    KILL_MONSTER,
    KILL_ENT
};

// ---- прототипы ----
struct Entity *generate_entities(struct Map *m, int level_depth,
                                 int *out_count, int extra_capacity,
                                 int heal_mult);
void free_entities(struct Entity *entities, int count);

int find_entity_at(const struct Entity *ents, int count, int x, int y);

int entity_interact(struct Entity *ents, int count,
                    struct Map *m, struct Player *player,
                    int tx, int ty,
                    char item_names[MAX_ITEMS][MAX_NAME_LEN],
                    char *event, int event_size,
                    enum KillType *out_kill);

void spawn_ents(struct Entity *ents, int *count, int max_ents,
                struct Map *m, int depth);

void entity_render(struct Map *m, const struct Entity *ents, int count);

#endif // ENTITY_H