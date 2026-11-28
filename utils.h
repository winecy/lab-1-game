#ifndef UTILS_H
#define UTILS_H

// константы----------------------------------------------------------------
#define PLAYER_NAME_MAX   32
#define MAX_ITEMS         10
#define MAX_NAME_LEN      32
#define HOURS_PER_DAY     24

#define SLEEP_HOUR        8
#define NIGHT_HOUR        2

#define ITEMS_FILE   "items.txt"
#define DIARY_FILE   "diary.txt"
#define INPUT_FILE   "input.txt"
#define OUTPUT_FILE  "output.txt"

#define GOLD_MULTIPLIER     10
#define FLOOR_STAMINA_COST   5
#define FLOOR_TIME_COST      1
#define GOLD_EVAC_PENALTY    2

#define START_HP       100
#define START_STAMINA   50
#define START_GOLD     100
#define START_ATTACK     5
#define START_DEFENSE    2

#define ACTION_STAMINA_COST   2
#define OVERLOAD_STAMINA_COST 3

#define EVENT_MSG_MAX   128
#define PROMPT_BUF_MAX  128

// --- Экологический баланс ---
#define ECO_GREEDY_THRESHOLD   50   // % убийств для гнева
#define ECO_CAREFUL_THRESHOLD  10   // % убийств для бережности
#define ECO_ENT_SPAWN_COUNT     3   // макс. Энтов за раз
#define ECO_CAPACITY_EXTRA      5   // запас памяти под спавн
#define ECO_CAREFUL_HEAL_MULT   2   // во сколько раз больше аптечек

// прототипы утилит (реализация — utils.c)----------------------------------
int  read_int_safe(const char *prompt, int min, int max);
void read_string_safe(const char *prompt, char *buffer, int size);
void load_item_names(char item_names[MAX_ITEMS][MAX_NAME_LEN]);
void analyze_logs(void);

#endif // UTILS_H