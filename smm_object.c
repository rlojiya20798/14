#include "smm_object.h"
#include <string.h>

static const char *const smmNodeName[] = {
    "lecture", "restaurant", "laboratory", "home",
    "gotoLab", "foodChance", "festival"
};

static const char *const smmGradeName[] = {
    "A+", "A0", "A-", "B+", "B0", "B-", "C+", "C0", "C-"
};

typedef struct {
    char name[MAX_CHARNAME];
    smmNode_e type;
    int credit;
    int energy;
} smmNode_t;

typedef struct {
    char name[MAX_CHARNAME];
    int energy;
} smmFood_t;

typedef struct {
    char text[MAX_CHARNAME];
} smmFestival_t;

typedef struct {
    char name[MAX_CHARNAME];
    int position;
    int energy;
    int credits;
    int labDifficulty;
    int graduated;
} smmPlayer_t;

typedef struct {
    char lectureName[MAX_CHARNAME];
    smmGrade_e grade;
    int credit;
} smmGradeRecord_t;

static void copyText(char *destination, const char *source, size_t size)
{
    if (size == 0) return;
    if (source == NULL) source = "";
    strncpy(destination, source, size - 1);
    destination[size - 1] = '\0';
}

void *smmObj_genNode(const char *name, int type, int credit, int energy)
{
    if (name == NULL || type < 0 || type >= 7) return NULL;
    smmNode_t *node = calloc(1, sizeof(*node));
    if (node == NULL) return NULL;
    copyText(node->name, name, sizeof(node->name));
    node->type = (smmNode_e)type;
    node->credit = credit;
    node->energy = energy;
    return node;
}

void *smmObj_genFood(const char *name, int energy)
{
    if (name == NULL) return NULL;
    smmFood_t *food = calloc(1, sizeof(*food));
    if (food == NULL) return NULL;
    copyText(food->name, name, sizeof(food->name));
    food->energy = energy;
    return food;
}

void *smmObj_genFestival(const char *text)
{
    if (text == NULL) return NULL;
    smmFestival_t *card = calloc(1, sizeof(*card));
    if (card == NULL) return NULL;
    copyText(card->text, text, sizeof(card->text));
    return card;
}

void *smmObj_genPlayer(const char *name, int initialEnergy)
{
    if (name == NULL) return NULL;
    smmPlayer_t *player = calloc(1, sizeof(*player));
    if (player == NULL) return NULL;
    copyText(player->name, name, sizeof(player->name));
    player->energy = initialEnergy;
    return player;
}

void *smmObj_genGrade(const char *lectureName, smmGrade_e grade, int credit)
{
    if (lectureName == NULL || (int)grade < 0 || (int)grade >= 9) return NULL;
    smmGradeRecord_t *record = calloc(1, sizeof(*record));
    if (record == NULL) return NULL;
    copyText(record->lectureName, lectureName, sizeof(record->lectureName));
    record->grade = grade;
    record->credit = credit;
    return record;
}

const char *smmObj_getBoardNodeName(const void *object)
{
    return object == NULL ? NULL : ((const smmNode_t *)object)->name;
}

smmNode_e smmObj_getNodeType(const void *object)
{
    return object == NULL ? (smmNode_e)-1 : ((const smmNode_t *)object)->type;
}

int smmObj_getNodeCredit(const void *object)
{
    return object == NULL ? -1 : ((const smmNode_t *)object)->credit;
}

int smmObj_getNodeEnergy(const void *object)
{
    return object == NULL ? -1 : ((const smmNode_t *)object)->energy;
}

const char *smmObj_getNodeName(smmNode_e type)
{
    return (int)type < 0 || (int)type >= 7 ? "unknown" : smmNodeName[type];
}

const char *smmObj_getGradeName(smmGrade_e grade)
{
    return (int)grade < 0 || (int)grade >= 9 ? "?" : smmGradeName[grade];
}

const char *smmObj_getFoodName(const void *object)
{
    return object == NULL ? NULL : ((const smmFood_t *)object)->name;
}

int smmObj_getFoodEnergy(const void *object)
{
    return object == NULL ? 0 : ((const smmFood_t *)object)->energy;
}

const char *smmObj_getFestivalText(const void *object)
{
    return object == NULL ? NULL : ((const smmFestival_t *)object)->text;
}

const char *smmObj_getPlayerName(const void *object)
{
    return object == NULL ? NULL : ((const smmPlayer_t *)object)->name;
}

int smmObj_getPlayerPosition(const void *object)
{
    return object == NULL ? 0 : ((const smmPlayer_t *)object)->position;
}

int smmObj_getPlayerEnergy(const void *object)
{
    return object == NULL ? 0 : ((const smmPlayer_t *)object)->energy;
}

int smmObj_getPlayerCredits(const void *object)
{
    return object == NULL ? 0 : ((const smmPlayer_t *)object)->credits;
}

int smmObj_isGraduated(const void *object)
{
    return object != NULL && ((const smmPlayer_t *)object)->graduated;
}

int smmObj_getPlayerLabDifficulty(const void *object)
{
    return object == NULL ? 0 : ((const smmPlayer_t *)object)->labDifficulty;
}

void smmObj_setPlayerPosition(void *object, int position)
{
    if (object != NULL) ((smmPlayer_t *)object)->position = position;
}

void smmObj_setPlayerLabDifficulty(void *object, int difficulty)
{
    if (object != NULL) ((smmPlayer_t *)object)->labDifficulty = difficulty;
}

void smmObj_setPlayerGraduated(void *object, int graduated)
{
    if (object != NULL) ((smmPlayer_t *)object)->graduated = graduated != 0;
}

void smmObj_addPlayerEnergy(void *object, int amount)
{
    if (object == NULL) return;
    smmPlayer_t *player = object;
    player->energy += amount;
}

void smmObj_addPlayerCredits(void *object, int amount)
{
    if (object == NULL) return;
    smmPlayer_t *player = object;
    player->credits += amount;
}

const char *smmObj_getGradeLectureName(const void *object)
{
    return object == NULL ? NULL : ((const smmGradeRecord_t *)object)->lectureName;
}

smmGrade_e smmObj_getGrade(const void *object)
{
    return object == NULL ? (smmGrade_e)-1 : ((const smmGradeRecord_t *)object)->grade;
}

int smmObj_getGradeCredit(const void *object)
{
    return object == NULL ? 0 : ((const smmGradeRecord_t *)object)->credit;
}

float smmObj_getGradeScore(smmGrade_e grade)
{
    static const float scores[] = {4.3f, 4.0f, 3.7f, 3.4f, 3.0f, 2.7f, 2.4f, 2.0f, 1.7f};
    if ((int)grade < 0 || (int)grade >= 9) return 0.0f;
    return scores[grade];
}
