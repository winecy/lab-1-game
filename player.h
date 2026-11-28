#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"
#include "inventory_weight.h"

struct Player {
    char name[PLAYER_NAME_MAX];
    int  hp;
    int  max_hp;
    int  stamina;
    int  max_stamina;
    int  gold;
    int  attack;
    int  defense;
    int  x, y;
    struct Backpack backpack;
};

struct Player *create_player(char item_names[MAX_ITEMS][MAX_NAME_LEN]);
void free_player(struct Player *player);
void show_player_card(struct Player *player, int day, int hour,
                      char item_names[MAX_ITEMS][MAX_NAME_LEN]);
void show_inventory(struct Player *player,
                    char item_names[MAX_ITEMS][MAX_NAME_LEN]);
void put_item(struct Player *player);
void drop_item(struct Player *player);
void unique_items(struct Player *player,
                  char item_names[MAX_ITEMS][MAX_NAME_LEN]);
void search_item(struct Player *player,
                 char item_names[MAX_ITEMS][MAX_NAME_LEN]);
void save_diary(struct Player *player, int day, int hour,
                char item_names[MAX_ITEMS][MAX_NAME_LEN],
                int floor_reached, int res_gathered, int monsters_killed);
void rest_player(struct Player *player);

#endif // PLAYER_H