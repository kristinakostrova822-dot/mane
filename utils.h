#ifndef UTILS_H
#define UTILS_H

#include "common.h"

struct Player; /* предварительное объявление: полный тип подключается в utils.c */

/* Каталог названий предметов (определяется в utils.c) */
extern char g_item_names[MAX_ITEMS][MAX_NAME_LEN];

/* Ввод пользователя */
int read_int(const char* prompt, int* out);
void get_farmer_name(char* name);

/* Безопасное имя предмета по ID ("" -> "???" при выходе за границы) */
const char* get_item_name(int id);

/* Время */
void advance_hours(int* day, int* hour, int hours);

/* Строки и каталог предметов */
int load_item_names(char item_names[MAX_ITEMS][MAX_NAME_LEN]);
int find_id_by_name(const char item_names[MAX_ITEMS][MAX_NAME_LEN], const char* search_name);

/* Работа с файлами */
void write_diary(const struct Player* p, int day, int hour);
void generate_letter(const struct Player* p, int current_day);

#endif /* UTILS_H */
