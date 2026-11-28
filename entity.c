#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "entity.h"
#include "map.h"
#include "inventory_weight.h"

// ---- static-хелперы ----

static int scale_int(int base, int num, int den, int depth)
{
    long long v = base;
    for (int i = 0; i < depth; i++) {
        v = v * num / den;
        if (v > 1000000) { v = 1000000; break; }
    }
    return (int)v;
}

static int calc_damage(int attack, int defense)
{
    int dmg = attack - defense / 2;
    return dmg < 1 ? 1 : dmg;
}

int find_entity_at(const struct Entity *ents, int count, int x, int y)
{
    for (int i = 0; i < count; i++)
        if (ents[i].is_alive && ents[i].x == x && ents[i].y == y)
            return i;
    return -1;
}

static enum EntityType random_type(int heal_mult)
{
    int r = rand() % 100;
    enum EntityType base_type;
    
    // Базовые шансы (без бонуса)
    if (r < 40)      base_type = ENT_TREE;
    else if (r < 65) base_type = ENT_ROCK;
    else if (r < 80) base_type = ENT_HEAL;
    else             base_type = ENT_MONSTER;

    // Если активен бонус бережности (heal_mult > 1),
    // с шансом 50% заменяем деревья и камни на целебные кусты.
    // Это честно удваивает плотность кустов.
    if (heal_mult > 1 && (base_type == ENT_TREE || base_type == ENT_ROCK)) {
        if (rand() % 100 < 50) {
            return ENT_HEAL;
        }
    }
    
    return base_type;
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
        e->symbol = 'T';
        e->max_hp = scale_int(TREE_BASE_HP, ENTITY_HP_MULT_NUM, ENTITY_HP_MULT_DEN, depth);
        e->hp = e->max_hp;
        e->drop_item_id = TREE_DROP_ITEM_ID;
        break;
    case ENT_ROCK:
        e->symbol = 'R';
        e->max_hp = scale_int(ROCK_BASE_HP, ENTITY_HP_MULT_NUM, ENTITY_HP_MULT_DEN, depth);
        e->hp = e->max_hp;
        e->drop_item_id = ROCK_DROP_ITEM_ID;
        break;
    case ENT_HEAL:
        e->symbol = '+';
        e->max_hp = 1;
        e->hp = 1;
        break;
    case ENT_MONSTER:
        e->symbol = 'M';
        e->max_hp = scale_int(MONSTER_BASE_HP, ENTITY_HP_MULT_NUM, ENTITY_HP_MULT_DEN, depth);
        e->hp = e->max_hp;
        e->attack = scale_int(MONSTER_BASE_ATK, ENTITY_ATK_MULT_NUM, ENTITY_ATK_MULT_DEN, depth);
        e->defense = depth / 2;
        e->gold_reward = scale_int(MONSTER_BASE_GOLD, ENTITY_GOLD_MULT_NUM, ENTITY_GOLD_MULT_DEN, depth);
        e->drop_item_id = MONSTER_TROPHY_ITEM_ID;
        break;
    case ENT_ENT:
        e->symbol = 'E';
        e->max_hp = scale_int(ENT_BASE_HP, ENTITY_HP_MULT_NUM, ENTITY_HP_MULT_DEN, depth);
        e->hp = e->max_hp;
        e->attack = scale_int(ENT_BASE_ATK, ENTITY_ATK_MULT_NUM, ENTITY_ATK_MULT_DEN, depth);
        e->defense = ENT_BASE_DEF;
        e->gold_reward = 0;
        e->drop_item_id = TREE_DROP_ITEM_ID;
        break;
    }
}

// ---- генерация ----

struct Entity *generate_entities(struct Map *m, int level_depth,
                                 int *out_count, int extra_capacity,
                                 int heal_mult)
{
    *out_count = 0;
    if (m == NULL) return NULL;

    int area = (m->height - 2) * (m->width - 2);
    int count = area * ENTITY_DENSITY_PCT / 100;
    if (count < ENTITY_MIN_COUNT) count = ENTITY_MIN_COUNT;

    int total = count + extra_capacity;
    struct Entity *ents = malloc(total * sizeof(*ents));
    if (!ents) {
        printf("Ошибка: не удалось выделить память под сущности!\n");
        return NULL;
    }

    int made = 0, guard = 0, guard_max = count * ENTITY_GEN_GUARD_MULT;
    while (made < count && guard++ < guard_max) {
        int x = 1 + rand() % (m->width  - 2);
        int y = 1 + rand() % (m->height - 2);
        if (m->cells[y][x] != CELL_FLOOR) continue;
        if (x == m->campfire_x && y == m->campfire_y) continue;
        if (find_entity_at(ents, made, x, y) >= 0) continue;
        if (x == m->width / 2 && y == m->height / 2) continue;

        fill_entity(&ents[made], random_type(heal_mult), x, y, level_depth);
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

// ---- спавн Энтов ----

void spawn_ents(struct Entity *ents, int *count, int max_ents,
                struct Map *m, int depth)
{
    int spawned = 0;
    int attempts = 0;
    while (spawned < ECO_ENT_SPAWN_COUNT && attempts < 100) {
        attempts++;
        int x = 1 + rand() % (m->width  - 2);
        int y = 1 + rand() % (m->height - 2);
        if (m->cells[y][x] != CELL_FLOOR) continue;
        if (x == m->campfire_x && y == m->campfire_y) continue;
        if (find_entity_at(ents, *count, x, y) >= 0) continue;
        if (*count >= max_ents) break;

        fill_entity(&ents[*count], ENT_ENT, x, y, depth);
        (*count)++;
        spawned++;
    }
    if (spawned > 0) {
        printf("\n*** ГНЕВ ПРИРОДЫ! На этаже появились Энты (%d)! ***\n\n", spawned);
    }
}

// ---- взаимодействие ----

int entity_interact(struct Entity *ents, int count,
                    struct Map *m, struct Player *player,
                    int tx, int ty,
                    char item_names[MAX_ITEMS][MAX_NAME_LEN],
                    char *event, int event_size,
                    enum KillType *out_kill)
{
    if (out_kill) *out_kill = KILL_NONE;

    int idx = find_entity_at(ents, count, tx, ty);
    if (idx < 0) return INTERACT_BLOCKED;
    struct Entity *e = &ents[idx];

    player->stamina -= ACTION_STAMINA_COST;

    switch (e->type) {
    case ENT_TREE:
    case ENT_ROCK: {
        int dmg = calc_damage(player->attack, 0);
        e->hp -= dmg;
        const char *what = (e->type == ENT_TREE) ? "дереву" : "камню";
        if (e->hp <= 0) {
            e->is_alive = 0;
            m->cells[ty][tx] = CELL_FLOOR;
            if (out_kill) *out_kill = (e->type == ENT_TREE) ? KILL_TREE : KILL_ROCK;
            int id = e->drop_item_id;
            if (id > 0 && id < MAX_ITEMS &&
                backpack_add(&player->backpack, id) == 0) {
                snprintf(event, event_size, "Вы добыли %s! (урон %d)", item_names[id], dmg);
            } else {
                snprintf(event, event_size, "Рюкзак полон! Ресурс пропал.");
            }
        } else {
            snprintf(event, event_size, "Удар по %s: -%d HP (осталось %d/%d)",
                     what, dmg, e->hp, e->max_hp);
        }
        break;
    }
    case ENT_HEAL: {
        e->is_alive = 0;
        m->cells[ty][tx] = CELL_FLOOR;
        int hp_before = player->hp, st_before = player->stamina;
        player->hp += HEAL_HP_RESTORE;
        if (player->hp > player->max_hp) player->hp = player->max_hp;
        player->stamina += HEAL_STAM_RESTORE;
        if (player->stamina > player->max_stamina) player->stamina = player->max_stamina;
        snprintf(event, event_size, "Исцеление: +%d HP, +%d вын.",
                 player->hp - hp_before, player->stamina - st_before);
        break;
    }
    case ENT_MONSTER:
    case ENT_ENT: {
        int dmg_to_monster = 0, dmg_to_hero = 0;
        while (e->hp > 0 && player->hp > 0) {
            int dmg = calc_damage(player->attack, e->defense);
            e->hp -= dmg;
            dmg_to_monster += dmg;
            if (e->hp <= 0) break;
            int back = calc_damage(e->attack, player->defense);
            player->hp -= back;
            dmg_to_hero += back;
        }
        if (player->hp <= 0) {
            player->hp = 0;
            snprintf(event, event_size, "Вы пали в бою! Противник нанёс %d урона.", dmg_to_hero);
            return INTERACT_HERO_DEAD;
        }
        e->is_alive = 0;
        m->cells[ty][tx] = CELL_FLOOR;
        player->gold += e->gold_reward;
        if (out_kill) *out_kill = (e->type == ENT_ENT) ? KILL_ENT : KILL_MONSTER;
        int trophy = 0;
        if (e->type == ENT_MONSTER && rand() % 100 < MONSTER_TROPHY_CHANCE) {
            if (backpack_add(&player->backpack, e->drop_item_id) == 0)
                trophy = 1;
        }
        snprintf(event, event_size, "%s побеждён! Урон: -%d%s",
                 e->type == ENT_ENT ? "Энт" : "Монстр",
                 dmg_to_hero,
                 trophy ? ", +трофей" : "");
        if (e->gold_reward > 0) {
            size_t len = strlen(event);
            snprintf(event + len, event_size - len, ", +%d золота", e->gold_reward);
        }
        break;
    }
    }

    if (player->stamina <= 0) {
        player->stamina = 0;
        snprintf(event, event_size, "Без сил...");
        return INTERACT_HERO_DEAD;
    }
    return INTERACT_OK;
}

void entity_render(struct Map *m, const struct Entity *ents, int count)
{
    printf("\n");
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) {
            char c = m->cells[y][x];
            for (int i = 0; i < count; i++) {
                if (ents[i].is_alive && ents[i].x == x && ents[i].y == y) {
                    c = ents[i].symbol;
                    break;
                }
            }
            putchar(c);
        }
        putchar('\n');
    }
}