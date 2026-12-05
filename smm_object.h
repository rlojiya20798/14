#ifndef smm_object_h
#define smm_object_h

#include "smm_common.h"

typedef enum {
    lecture,
    restaurant,
    laboratory,
    home,
    gotoLab,
    foodChance,
    festival
} smmNode_e;

typedef enum {
    grade_Aplus,
    grade_A0,
    grade_Aminus,
    grade_Bplus,
    grade_B0,
    grade_Bminus,
    grade_Cplus,
    grade_C0,
    grade_Cminus
} smmGrade_e;

/* Constructors return heap allocated opaque objects; the database owns them. */
void *smmObj_genNode(const char *name, int type, int credit, int energy);
void *smmObj_genFood(const char *name, int energy);
void *smmObj_genFestival(const char *text);
void *smmObj_genPlayer(const char *name, int initialEnergy);
void *smmObj_genGrade(const char *lectureName, smmGrade_e grade, int credit);

const char *smmObj_getBoardNodeName(const void *object);
smmNode_e smmObj_getNodeType(const void *object);
int smmObj_getNodeCredit(const void *object);
int smmObj_getNodeEnergy(const void *object);
const char *smmObj_getNodeName(smmNode_e type);
const char *smmObj_getGradeName(smmGrade_e grade);

const char *smmObj_getFoodName(const void *object);
int smmObj_getFoodEnergy(const void *object);
const char *smmObj_getFestivalText(const void *object);

const char *smmObj_getPlayerName(const void *object);
int smmObj_getPlayerPosition(const void *object);
int smmObj_getPlayerEnergy(const void *object);
int smmObj_getPlayerCredits(const void *object);
int smmObj_isGraduated(const void *object);
int smmObj_getPlayerLabDifficulty(const void *object);
void smmObj_setPlayerPosition(void *object, int position);
void smmObj_setPlayerLabDifficulty(void *object, int difficulty);
void smmObj_setPlayerGraduated(void *object, int graduated);
void smmObj_addPlayerEnergy(void *object, int amount);
void smmObj_addPlayerCredits(void *object, int amount);

const char *smmObj_getGradeLectureName(const void *object);
smmGrade_e smmObj_getGrade(const void *object);
int smmObj_getGradeCredit(const void *object);
float smmObj_getGradeScore(smmGrade_e grade);

#endif
