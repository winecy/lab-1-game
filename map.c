#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "map.h"
#include "inventory_weight.h"
#include "entity.h"
#include "utils.h"

// ---- память -------------------------------------------------------------
struct Map *create_map(int h, int w)
{
    struct Map *m = malloc(sizeof(*m));
    if (!m) return NULL;
    m->cells = malloc(h * sizeof(char *));
    if (!m->cells) { free(m); return NULL; }
    for (int i = 0; i < h; i++)
        if (!(m->cells[i] = malloc(w))) {
            while (i--) free(m->cells[i]);
            free(m->cells); free(m);
            return NULL;
        }
    m->height = h; m->width = w;
    m->floors_passed = 0;
    m->type = LOC_FOREST;
    m->campfire_x = m->campfire_y = -1;
    return m;
}

void free_map(struct Map *m)
{
    if (m == NULL) return;
    for (int i = 0; i < m->height; i++) free(m->cells[i]);
    free(m->cells);
    printf("Память карты по адресу %p успешно очищена\n", (void *)m);
    free(m);
}

static void free_map_quiet(struct Map *m)
{
    if (m == NULL) return;
    for (int i = 0; i < m->height; i++) free(m->cells[i]);
    free(m->cells);
    free(m);
}

static void resize_map_cells(struct Map *m, int h, int w)
{
    for (int i = 0; i < m->height; i++) free(m->cells[i]);
    free(m->cells);
    m->cells = malloc(h * sizeof(char *));
    for (int i = 0; i < h; i++) m->cells[i] = malloc(w);
    m->height = h; m->width = w;
}

// ---- BFS ----------------------------------------------------------------
static int bfs_reach(struct Map *m, int sx, int sy,
                     char reach[MAX_FOREST_SIZE][MAX_FOREST_SIZE])
{
    int h = m->height, w = m->width;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) reach[y][x] = 0;

    int qx[MAX_FOREST_SIZE * MAX_FOREST_SIZE];
    int qy[MAX_FOREST_SIZE * MAX_FOREST_SIZE];
    int head = 0, tail = 0;
    reach[sy][sx] = 1;
    qx[tail] = sx; qy[tail] = sy; tail++;

    const int dxs[4] = {0, 0, -1, 1}, dys[4] = {-1, 1, 0, 0};
    while (head < tail) {
        int cx = qx[head], cy = qy[head]; head++;
        for (int d = 0; d < 4; d++) {
            int nx = cx + dxs[d], ny = cy + dys[d];
            if (nx < 0 || nx >= w || ny < 0 || ny >= h || reach[ny][nx]) continue;
            char c = m->cells[ny][nx];
            if (c == CELL_WALL || c == CELL_ROCK || c == CELL_TREE) continue;
            reach[ny][nx] = 1;
            qx[tail] = nx; qy[tail] = ny; tail++;
        }
    }
    return tail;
}

// ---- лес ----------------------------------------------------------------
void generate_forest(struct Map *m, struct Player *player)
{
    int h = MIN_FOREST_SIZE + rand() % (MAX_FOREST_SIZE - MIN_FOREST_SIZE + 1);
    int w = MIN_FOREST_SIZE + rand() % (MAX_FOREST_SIZE - MIN_FOREST_SIZE + 1);
    resize_map_cells(m, h, w);

    m->type = LOC_FOREST;
    m->campfire_x = m->campfire_y = -1;

    // Периметр - непроходимые деревья, внутри - пол
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            m->cells[y][x] = (y == 0 || y == h-1 || x == 0 || x == w-1)
                             ? CELL_TREE : CELL_FLOOR;

    int side = rand() % 4, ex, ey, fx, fy;
    if (side == 0) { ey = 0;     ex = 1 + rand() % (w-2); fy = 1;     fx = ex; }
    if (side == 1) { ey = h - 1; ex = 1 + rand() % (w-2); fy = h - 2; fx = ex; }
    if (side == 2) { ex = 0;     ey = 1 + rand() % (h-2); fx = 1;     fy = ey; }
    if (side == 3) { ex = w - 1; ey = 1 + rand() % (h-2); fx = w - 2; fy = ey; }

    m->cells[ey][ex] = CELL_CAVE;
    m->cells[fy][fx] = CELL_FLOOR;

    int hx = w / 2, hy = h / 2;
    if (m->cells[hy][hx] != CELL_FLOOR) {
        int done = 0;
        for (int y = 1; y < h - 1 && !done; y++)
            for (int x = 1; x < w - 1 && !done; x++)
                if (m->cells[y][x] == CELL_FLOOR) { hx = x; hy = y; done = 1; }
    }
    m->cells[hy][hx] = CELL_HERO;
    player->x = hx; player->y = hy;

    for (int t = 0; t < 300 && m->campfire_x == -1; t++) {
        int cx = 1 + rand() % (w-2), cy = 1 + rand() % (h-2);
        if (m->cells[cy][cx] == CELL_FLOOR) {
            m->cells[cy][cx] = CELL_CAMP;
            m->campfire_x = cx; m->campfire_y = cy;
        }
    }
}

// ---- пещера -------------------------------------------------------------
void generate_cave(struct Map *m, struct Player *player)
{
    int h = MIN_CAVE_SIZE + rand() % (MAX_CAVE_SIZE - MIN_CAVE_SIZE + 1);
    int w = MIN_CAVE_SIZE + rand() % (MAX_CAVE_SIZE - MIN_CAVE_SIZE + 1);
    resize_map_cells(m, h, w);

    m->type = LOC_CAVE;
    m->campfire_x = m->campfire_y = -1;

    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int edge = (x == 0 || y == 0 || x == w-1 || y == h-1);
            m->cells[y][x] = edge ? CELL_WALL
                                  : (rand() % 100 < 25 ? CELL_ROCK : CELL_FLOOR);
        }

    int hx = -1, hy = -1;
    for (int y = 1; y < h - 1 && hx == -1; y++)
        for (int x = 1; x < w - 1; x++)
            if (m->cells[y][x] == CELL_FLOOR) { hx = x; hy = y; break; }
    if (hx == -1) { hx = 1; hy = 1; m->cells[hy][hx] = CELL_FLOOR; }
    m->cells[hy][hx] = CELL_HERO;
    player->x = hx; player->y = hy;

    int need = ((h-2) * (w-2)) / 3; if (need < 3) need = 3;
    char reach[MAX_FOREST_SIZE][MAX_FOREST_SIZE];
    for (int t = 0; t < 100; t++) {
        if (bfs_reach(m, hx, hy, reach) >= need) break;
        int done = 0;
        for (int y = 1; y < h - 1 && !done; y++)
            for (int x = 1; x < w - 1 && !done; x++) {
                if (m->cells[y][x] != CELL_ROCK) continue;
                if ((y > 0 && reach[y-1][x]) || (y < h-1 && reach[y+1][x]) ||
                    (x > 0 && reach[y][x-1]) || (x < w-1 && reach[y][x+1])) {
                    m->cells[y][x] = CELL_FLOOR; done = 1;
                }
            }
        if (!done) break;
    }
    bfs_reach(m, hx, hy, reach);

    int best = -1, ox = -1, oy = -1;
    for (int y = 1; y < h - 1; y++)
        for (int x = 1; x < w - 1; x++) {
            if (!reach[y][x] || m->cells[y][x] != CELL_FLOOR) continue;
            if (x == hx && y == hy) continue;
            int open = 0;
            if (m->cells[y-1][x] == CELL_FLOOR || m->cells[y-1][x] == CELL_HERO) open++;
            if (m->cells[y+1][x] == CELL_FLOOR || m->cells[y+1][x] == CELL_HERO) open++;
            if (m->cells[y][x-1] == CELL_FLOOR || m->cells[y][x-1] == CELL_HERO) open++;
            if (m->cells[y][x+1] == CELL_FLOOR || m->cells[y][x+1] == CELL_HERO) open++;
            if (open < 2) continue;
            int d = (x-hx)*(x-hx) + (y-hy)*(y-hy);
            if (d > best) { best = d; ox = x; oy = y; }
        }

    if (ox == -1) {
        const int dxs[4] = {0,0,-1,1}, dys[4] = {-1,1,0,0};
        for (int d = 0; d < 4; d++) {
            int nx = hx+dxs[d], ny = hy+dys[d];
            if (nx <= 0 || nx >= w-1 || ny <= 0 || ny >= h-1) continue;
            if (m->cells[ny][nx] == CELL_ROCK) m->cells[ny][nx] = CELL_FLOOR;
            if (m->cells[ny][nx] == CELL_FLOOR) { ox = nx; oy = ny; break; }
        }
    }
    if (ox != -1) m->cells[oy][ox] = CELL_CAVE;
}

// ---- вывод --------------------------------------------------------------
void print_map(struct Map *m)
{
    printf("\n");
    for (int y = 0; y < m->height; y++) {
        for (int x = 0; x < m->width; x++) putchar(m->cells[y][x]);
        putchar('\n');
    }
}

// ---- ход ----------------------------------------------------------------
int move_hero(struct Map *m, struct Player *player, int dx, int dy)
{
    int nx = player->x + dx, ny = player->y + dy;
    if (nx < 0 || nx >= m->width || ny < 0 || ny >= m->height) return MOVE_BLOCKED;

    char c = m->cells[ny][nx];
    // Блокируем стены, деревья периметра и камни пещеры
    if (c == CELL_WALL || c == CELL_TREE || c == CELL_ROCK) return MOVE_BLOCKED;

    int at_camp = (m->type == LOC_FOREST &&
                   player->x == m->campfire_x && player->y == m->campfire_y);

    if (c == CELL_CAVE) {
        m->cells[player->y][player->x] = at_camp ? CELL_CAMP : CELL_FLOOR;
        player->x = nx; player->y = ny;
        return MOVE_CAVE_ENTRANCE;
    }

    m->cells[player->y][player->x] = at_camp ? CELL_CAMP : CELL_FLOOR;
    player->x = nx; player->y = ny;
    m->cells[ny][nx] = CELL_HERO;
    if (c == CELL_CAMP) return MOVE_CAMP;
    return MOVE_OK;
}

// ---- приключение --------------------------------------------------------
void run_adventure(struct Player *player, int *day, int *hour,
                   char item_names[MAX_ITEMS][MAX_NAME_LEN])
{
    if (!player) { printf("Сначала создайте персонажа!\n"); return; }
    if (player->stamina <= 0) { printf("Нет выносливости! Отдохните.\n"); return; }
    if (*hour >= NIGHT_HOUR && *hour < SLEEP_HOUR)
    { printf("Сейчас ночь — фермер должен спать!\n"); return; }

    struct Map *m = create_map(MIN_FOREST_SIZE, MIN_FOREST_SIZE);
    if (!m) { printf("Ошибка памяти!\n"); return; }

    generate_forest(m, player);
    
    int heal_mult = 1;
    int ent_count = 0;
    struct Entity *ents = generate_entities(m, m->floors_passed, &ent_count, ECO_CAPACITY_EXTRA, heal_mult);
    int max_ents = ent_count + ECO_CAPACITY_EXTRA;

    int total_res = 0;
    for (int i = 0; i < ent_count; i++)
        if (ents[i].type == ENT_TREE || ents[i].type == ENT_MONSTER) total_res++;

    int killed_res = 0, anger_triggered = 0, eco_reward = 0;
    char event[EVENT_MSG_MAX] = "Вы вошли в лес...";
    int running = 1, evacuate = 0;
    int trip_resources = 0, trip_monsters = 0;

    while (running) {
        entity_render(m, ents, ent_count);
        printf("HP:%d/%d | Вын:%d/%d | Атака:%d | Защита:%d | Золото:%d | Этаж:%d | Время:%d:00\n",
               player->hp, player->max_hp, player->stamina, player->max_stamina,
               player->attack, player->defense, player->gold, m->floors_passed + 1, *hour);
        printf("Вес:%d/%d [%s]\n",
               player->backpack.current_weight, player->backpack.max_capacity,
               load_state_name(player->backpack.state));
        printf("Гнев природы: %d%% | ", total_res > 0 ? killed_res * 100 / total_res : 0);
        printf("Событие: %s\n", event);
        printf("Ход (WASD / Q) > ");

        char cmd; int ch;
        if (scanf(" %c", &cmd) != 1) break;
        while ((ch = getchar()) != '\n' && ch != EOF) {}
        cmd = toupper((unsigned char)cmd);

        if (cmd == 'Q') {
            if (m->type == LOC_FOREST && player->x == m->campfire_x && player->y == m->campfire_y) {
                printf("Домой! Этажей: %d, золото: %d\n", m->floors_passed, player->gold);
                save_diary(player, *day, *hour, item_names, m->floors_passed, trip_resources, trip_monsters);
                running = 0;
            } else if (m->type == LOC_FOREST)
                printf("Домой только с костра ^.\n");
            else
                printf("Из пещеры — ищите O.\n");
            continue;
        }

        int dx = 0, dy = 0;
        if      (cmd == 'W') dy = -1;
        else if (cmd == 'S') dy =  1;
        else if (cmd == 'A') dx = -1;
        else if (cmd == 'D') dx =  1;
        else { snprintf(event, EVENT_MSG_MAX, "?"); continue; }

        int tx = player->x + dx, ty = player->y + dy;
        int ent_idx = find_entity_at(ents, ent_count, tx, ty);

        if (ent_idx >= 0) {
            enum KillType killed = KILL_NONE;
            int r = entity_interact(ents, ent_count, m, player, tx, ty, item_names, event, EVENT_MSG_MAX, &killed);
            
            if (killed == KILL_TREE || killed == KILL_MONSTER || killed == KILL_ENT) {
                killed_res++;
                if (killed == KILL_TREE) trip_resources++;
                if (killed == KILL_MONSTER || killed == KILL_ENT) trip_monsters++;
                
                if (!anger_triggered && total_res > 0 && killed_res * 100 / total_res >= ECO_GREEDY_THRESHOLD) {
                    anger_triggered = 1;
                    spawn_ents(ents, &ent_count, max_ents, m, m->floors_passed);
                }
            }
            if (r == INTERACT_HERO_DEAD) { evacuate = 1; running = 0; }
            if (*hour >= NIGHT_HOUR && *hour < SLEEP_HOUR) {
                printf("Ночь...\n"); evacuate = 1; running = 0;
            }
            continue;
        }

        int r = move_hero(m, player, dx, dy);

        if (r == MOVE_BLOCKED) {
            snprintf(event, EVENT_MSG_MAX, "Туда нельзя.");
        } else if (r == MOVE_CAMP) {
            snprintf(event, EVENT_MSG_MAX, "У костра. Q — домой.");
        } else if (r == MOVE_OK) {
            int cost = step_stamina_cost(&player->backpack);
            player->stamina -= cost;
            if (cost > 1)
                snprintf(event, EVENT_MSG_MAX, "Перегруз! -%d вын.", cost);
            else
                snprintf(event, EVENT_MSG_MAX, "Шаг.");
            if (player->stamina <= 0) {
                player->stamina = 0;
                snprintf(event, EVENT_MSG_MAX, "Без сил...");
                evacuate = 1; running = 0;
            }
        } else if (r == MOVE_CAVE_ENTRANCE) {
            int was_forest = (m->type == LOC_FOREST);
            int old_x = player->x, old_y = player->y;

            free_entities(ents, ent_count);
            ents = NULL; ent_count = 0;
            free_map_quiet(m);
            m = create_map(MIN_FOREST_SIZE, MIN_FOREST_SIZE);
            if (!m) { printf("Ошибка памяти!\n"); return; }

            if (was_forest) {
                generate_cave(m, player);
                ents = generate_entities(m, m->floors_passed, &ent_count, ECO_CAPACITY_EXTRA, 1);
                max_ents = ent_count + ECO_CAPACITY_EXTRA;
                snprintf(event, EVENT_MSG_MAX, "Вы вошли в пещеру...");
            } else {
                if (total_res > 0 && killed_res * 100 / total_res <= ECO_CAREFUL_THRESHOLD) {
                    eco_reward = 1;
                    printf("\n*** Природа благодарна! Больше целебных кустов! ***\n");
                } else {
                    eco_reward = 0;
                }

                m->floors_passed++;
                generate_forest(m, player);

                *hour += FLOOR_TIME_COST;
                if (*hour >= HOURS_PER_DAY) { *hour %= HOURS_PER_DAY; (*day)++; }
                player->stamina -= FLOOR_STAMINA_COST;
                player->gold += GOLD_MULTIPLIER * m->floors_passed;

                int gx = old_x, gy = old_y;
                if (dy == -1) gy = m->height - 2;
                if (dy ==  1) gy = 1;
                if (dx == -1) gx = m->width - 2;
                if (dx ==  1) gx = 1;
                if (gx < 1) gx = 1;
                if (gx >= m->width  - 1) gx = m->width  - 2;
                if (gy < 1) gy = 1;
                if (gy >= m->height - 1) gy = m->height - 2;
                if (m->cells[gy][gx] != CELL_FLOOR) {
                    for (int ry = 1; ry < m->height - 1; ry++) {
                        int done = 0;
                        for (int rx = 1; rx < m->width - 1; rx++)
                            if (m->cells[ry][rx] == CELL_FLOOR) {
                                gx = rx; gy = ry; done = 1; break;
                            }
                        if (done) break;
                    }
                }
                m->cells[player->y][player->x] = CELL_FLOOR;
                player->x = gx; player->y = gy;
                m->cells[gy][gx] = CELL_HERO;

                heal_mult = eco_reward ? ECO_CAREFUL_HEAL_MULT : 1;
                ents = generate_entities(m, m->floors_passed, &ent_count, ECO_CAPACITY_EXTRA, heal_mult);
                max_ents = ent_count + ECO_CAPACITY_EXTRA;

                total_res = 0;
                for (int i = 0; i < ent_count; i++)
                    if (ents[i].type == ENT_TREE || ents[i].type == ENT_MONSTER) total_res++;
                killed_res = 0;
                anger_triggered = 0;
                
                snprintf(event, EVENT_MSG_MAX, "Новый лес. Этаж: %d, золото: %d", m->floors_passed + 1, player->gold);
            }

            if (*hour >= NIGHT_HOUR && *hour < SLEEP_HOUR) {
                printf("Ночь...\n"); evacuate = 1; running = 0;
            } else if (player->stamina <= 0) {
                player->stamina = 0;
                printf("Без сил...\n"); evacuate = 1; running = 0;
            }
        }
    }

    if (evacuate) {
        player->gold /= GOLD_EVAC_PENALTY;
        printf("Эвакуация! Золото: %d\n", player->gold);
        save_diary(player, *day, *hour, item_names, m->floors_passed, trip_resources, trip_monsters);
    }

    free_entities(ents, ent_count);
    free_map(m);
}