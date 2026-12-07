#ifndef UTILS_H
#define UTILS_H

#include "player.h"
#include "entity.h"

#define MAX_LINE_LEN 256

/* Ввод пользователя */
void get_farmer_name(char* name);
int read_int(const char* prompt, int* out);

/* Время */
void advance_hours(int* day, int* hour, int hours);

/* Файлы и строки */
int load_item_names(char item_names[MAX_ITEMS][MAX_NAME_LEN]);
int find_id_by_name(const char item_names[MAX_ITEMS][MAX_NAME_LEN], const char* search_name);
void generate_letter(const Player* p, int current_day);
void write_adventure_report(const AdventureReport* rep);

#endif /* UTILS_H */
