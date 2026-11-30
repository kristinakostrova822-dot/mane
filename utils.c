#include "utils.h"
#include "player.h"

char g_item_names[MAX_ITEMS][MAX_NAME_LEN];

static const char* default_names[MAX_ITEMS] = {
    "Пусто", "Дерево", "Камень", "Семена", "Железо",
    "Золото", "Яблоко", "Зелье", "Верёвка", "Факел"
};

int read_int(const char* prompt, int* out) {
    printf("%s", prompt);
    int v;
    if (scanf("%d", &v) != 1) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {}
        return 0;
    }
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
    *out = v;
    return 1;
}

void get_farmer_name(char* name) {
    printf("Введите имя фермера: ");
    if (!fgets(name, MAX_FARMER_NAME, stdin)) {
        name[0] = '\0';
        return;
    }
    size_t len = strlen(name);
    if (len > 0 && name[len - 1] == '\n') name[len - 1] = '\0';
    if (strlen(name) == 0) strcpy(name, "Фермер");
}

const char* get_item_name(int id) {
    if (id < 0 || id >= MAX_ITEMS) return "???";
    return g_item_names[id];
}

void advance_hours(int* day, int* hour, int hours) {
    *hour += hours;
    while (*hour >= 24) {
        *hour -= 24;
        (*day)++;
    }
}

int load_item_names(char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    FILE* f = fopen("items.txt", "r");
    if (!f) {
        printf("[Предупреждение] Файл items.txt не найден. Используем стандартные названия.\n");
        for (int i = 0; i < MAX_ITEMS; i++) {
            strncpy(item_names[i], default_names[i], MAX_NAME_LEN - 1);
            item_names[i][MAX_NAME_LEN - 1] = '\0';
        }
        return 0;
    }

    char line[MAX_NAME_LEN];
    int count = 0;
    while (count < MAX_ITEMS && fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';
        strncpy(item_names[count], line, MAX_NAME_LEN - 1);
        item_names[count][MAX_NAME_LEN - 1] = '\0';
        count++;
    }
    fclose(f);

    while (count < MAX_ITEMS) {
        strncpy(item_names[count], default_names[count], MAX_NAME_LEN - 1);
        item_names[count][MAX_NAME_LEN - 1] = '\0';
        count++;
    }
    return 1;
}

int find_id_by_name(const char item_names[MAX_ITEMS][MAX_NAME_LEN], const char* search_name) {
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (strcmp(item_names[i], search_name) == 0) return i;
    }
    return -1;
}

void write_diary(const struct Player* p, int day, int hour) {
    FILE* diary = fopen("diary.txt", "a");
    if (!diary) {
        printf("Не удалось открыть diary.txt для записи.\n");
        return;
    }

    fprintf(diary, "=== Дневник фермера ===\n");
    fprintf(diary, "Имя фермера: %s\n", p->name);
    fprintf(diary, "Дата: День %d, %02d:00\n", day, hour);
    fprintf(diary, "Здоровье: %d/%d, Выносливость: %d/%d, Золото: %d\n",
            p->hp, p->max_hp, p->stamina, p->max_stamina, p->gold);
    fprintf(diary, "Макс. здоровье: %d, Атака: %d, Защита: %d\n",
            p->max_hp, p->attack + p->attack_mod, p->defense + p->defense_mod);
    fprintf(diary, "Инвентарь:\n");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        fprintf(diary, "Слот %d: [%d] - %s\n", i, p->inventory[i], get_item_name(p->inventory[i]));
    }
    fprintf(diary, "========================\n\n");
    fclose(diary);
}

void generate_letter(const struct Player* p, int current_day) {
    FILE* fin = fopen("input.txt", "r");
    if (!fin) {
        printf("[Ошибка] Файл input.txt не найден! Создайте его с текстом письма и тегами <NAME>, <DAY>, <ITEM>.\n");
        return;
    }

    FILE* fout = fopen("output.txt", "w");
    if (!fout) {
        printf("Не удалось создать output.txt.\n");
        fclose(fin);
        return;
    }

    char line[MAX_LINE_LEN];
    const char* item_in_slot0 = get_item_name(p->inventory[0]);

    while (fgets(line, sizeof(line), fin)) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[len - 1] = '\0';
            len--;
        }

        char result[MAX_LINE_LEN * 2];
        int pos = 0;

        for (size_t i = 0; i <= len; i++) {
            if (i + 6 <= len && strncmp(&line[i], "<NAME>", 6) == 0) {
                pos += sprintf(&result[pos], "%s", p->name);
                i += 5;
                continue;
            }
            else if (i + 5 <= len && strncmp(&line[i], "<DAY>", 5) == 0) {
                pos += sprintf(&result[pos], "%d", current_day);
                i += 4;
                continue;
            }
            else if (i + 6 <= len && strncmp(&line[i], "<ITEM>", 6) == 0) {
                pos += sprintf(&result[pos], "%s", item_in_slot0);
                i += 5;
                continue;
            }

            result[pos++] = line[i];
            if (pos >= (int)(sizeof(result) - 1)) break;
        }
        result[pos] = '\0';

        fprintf(fout, "%s\n", result);
    }

    fclose(fin);
    fclose(fout);
    printf("Письмо сгенерировано в output.txt\n");
}
