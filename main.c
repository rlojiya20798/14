#include <ctype.h>
#include <errno.h>
#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"

static int board_nr;
static int food_nr;
static int festival_nr;
static int player_nr;
static int turn;
static int lab_index = -1;
static int homeCharge;
static void **players;

static int readLine(char *buffer, size_t size)
{
    if (fgets(buffer, (int)size, stdin) == NULL) return 0;
    buffer[strcspn(buffer, "\r\n")] = '\0';
    return 1;
}

static int readInteger(const char *prompt, int min, int max, int *value)
{
    char line[128];
    char *end;
    long number;
    for (;;) {
        printf("%s", prompt);
        if (!readLine(line, sizeof(line))) return 0;
        errno = 0;
        number = strtol(line, &end, 10);
        while (isspace((unsigned char)*end)) end++;
        if (errno == 0 && end != line && *end == '\0' && number >= min && number <= max) {
            *value = (int)number;
            return 1;
        }
        printf("Invalid input. Enter a number from %d to %d.\n", min, max);
    }
}

static void waitForKey(const char *prompt)
{
    char line[64];
    printf("%s", prompt);
    (void)readLine(line, sizeof(line));
}

static int loadBoard(void)
{
    FILE *fp = fopen(BOARDFILEPATH, "r");
    char name[MAX_CHARNAME];
    int type, credit, energy, fields;
    if (fp == NULL) {
        fprintf(stderr, "[ERROR] failed to open %s. This file should be in the same directory of SMMarble.\n", BOARDFILEPATH);
        return 0;
    }
    puts("Reading board component......");
    while ((fields = fscanf(fp, "%199s %d %d %d", name, &type, &credit, &energy)) == 4) {
        void *node = smmObj_genNode(name, type, credit, energy);
        if (node == NULL || smmdb_addTail(LISTNO_NODE, node) != 0) {
            free(node);
            fclose(fp);
            fprintf(stderr, "[ERROR] failed to create a board object.\n");
            return 0;
        }
        if (type == laboratory && lab_index < 0) lab_index = board_nr;
        if (type == home && homeCharge == 0) homeCharge = energy;
        printf(" => %d. %s (%s), credit:%d, energy:%d\n",
               board_nr, name, smmObj_getNodeName((smmNode_e)type), credit, energy);
        board_nr++;
    }
    fclose(fp);
    if (fields != EOF || board_nr == 0 || lab_index < 0) {
        fprintf(stderr, "[ERROR] invalid board configuration.\n");
        return 0;
    }
    printf("Total number of board nodes : %d\n", board_nr);
    return 1;
}

static int loadFoodCards(void)
{
    FILE *fp = fopen(FOODFILEPATH, "r");
    char name[MAX_CHARNAME];
    int energy, fields;
    if (fp == NULL) {
        fprintf(stderr, "[ERROR] failed to open %s.\n", FOODFILEPATH);
        return 0;
    }
    puts("\nReading food card component......");
    while ((fields = fscanf(fp, "%199s %d", name, &energy)) == 2) {
        void *food = smmObj_genFood(name, energy);
        if (food == NULL || smmdb_addTail(LISTNO_FOODCARD, food) != 0) {
            free(food);
            fclose(fp);
            fprintf(stderr, "[ERROR] failed to create a food card.\n");
            return 0;
        }
        printf(" => %d. %s, charge:%d\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    if (fields != EOF || food_nr == 0) return 0;
    printf("Total number of food cards : %d\n", food_nr);
    return 1;
}

static int loadFestivalCards(void)
{
    const char *festivalPath = "marbleFestConfig.txt";
    FILE *fp = fopen(festivalPath, "r");
    char text[MAX_CHARNAME];
    if (fp == NULL) {
        festivalPath = FESTFILEPATH;
        fp = fopen(festivalPath, "r");
        if (fp == NULL) {
            fprintf(stderr, "[ERROR] failed to open marbleFestConfig.txt or %s.\n", FESTFILEPATH);
            return 0;
        }
    }
    puts("\nReading festival card component......");
    while (fgets(text, sizeof(text), fp) != NULL) {
        size_t length = strlen(text);
        while (length > 0 && (text[length - 1] == '\n' || text[length - 1] == '\r'))
            text[--length] = '\0';
        if (length == 0) continue;
        void *card = smmObj_genFestival(text);
        if (card == NULL || smmdb_addTail(LISTNO_FESTCARD, card) != 0) {
            free(card);
            fclose(fp);
            fprintf(stderr, "[ERROR] failed to create a festival card.\n");
            return 0;
        }
        printf(" => %d. %s\n", festival_nr, text);
        festival_nr++;
    }
    fclose(fp);
    if (festival_nr == 0) return 0;
    printf("Total number of festival cards : %d\n", festival_nr);
    return 1;
}

static void generatePlayers(void)
{
    char name[MAX_CHARNAME];
    players = calloc((size_t)player_nr, sizeof(*players));
    if (players == NULL) {
        fprintf(stderr, "[ERROR] failed to allocate players.\n");
        exit(1);
    }
    for (int i = 0; i < player_nr; i++) {
        printf("Input player %d name : ", i + 1);
        if (!readLine(name, sizeof(name))) name[0] = '\0';
        if (name[0] == '\0') snprintf(name, sizeof(name), "Player%d", i + 1);
        players[i] = smmObj_genPlayer(name, homeCharge);
        if (players[i] == NULL) {
            fprintf(stderr, "[ERROR] failed to create a player.\n");
            exit(1);
        }
    }
}

static int isGraduated(void)
{
    for (int i = 0; i < player_nr; i++)
        if (smmObj_isGraduated(players[i])) return i;
    return -1;
}

static float calcTotalGrade(int playerIndex)
{
    int list = LISTNO_OFFSET_GRADE + playerIndex;
    int creditTotal = 0;
    float weightedScore = 0.0f;
    for (int i = 0; i < smmdb_len(list); i++) {
        const void *record = smmdb_getData(list, i);
        int credit = smmObj_getGradeCredit(record);
        weightedScore += credit * smmObj_getGradeScore(smmObj_getGrade(record));
        creditTotal += credit;
    }
    return creditTotal == 0 ? 0.0f : weightedScore / creditTotal;
}

static void printGrades(int playerIndex)
{
    int list = LISTNO_OFFSET_GRADE + playerIndex;
    printf("\n--> Printing player %s's grade (average %f) ::::\n",
           smmObj_getPlayerName(players[playerIndex]), calcTotalGrade(playerIndex));
    for (int i = 0; i < smmdb_len(list); i++) {
        const void *record = smmdb_getData(list, i);
        printf("  => %s (credit:%d) : %s\n",
               smmObj_getGradeLectureName(record), smmObj_getGradeCredit(record),
               smmObj_getGradeName(smmObj_getGrade(record)));
    }
}

static const void *findGrade(int playerIndex, const char *lectureName)
{
    int list = LISTNO_OFFSET_GRADE + playerIndex;
    for (int i = 0; i < smmdb_len(list); i++) {
        const void *record = smmdb_getData(list, i);
        if (strcmp(smmObj_getGradeLectureName(record), lectureName) == 0) return record;
    }
    return NULL;
}

static int rolldie(int playerIndex)
{
    char line[64];
    printf(" Press any key to roll a die (press g to see grade): ");
    if (readLine(line, sizeof(line)) && tolower((unsigned char)line[0]) == 'g')
        printGrades(playerIndex);
    return rand() % MAX_DIE + 1;
}

static void goForward(int playerIndex, int step)
{
    void *player = players[playerIndex];
    for (int i = 0; i < step; i++) {
        int position = (smmObj_getPlayerPosition(player) + 1) % board_nr;
        smmObj_setPlayerPosition(player, position);
        const void *node = smmdb_getData(LISTNO_NODE, position);
        printf("  => Jump to %s\n", smmObj_getBoardNodeName(node));
        if (position == 0) {
            smmObj_addPlayerEnergy(player, homeCharge);
            printf("   -> returned to HOME! energy charged by %d (total : %d)\n",
                   homeCharge, smmObj_getPlayerEnergy(player));
            if (smmObj_getPlayerCredits(player) >= GRADUATE_CREDIT) {
                smmObj_setPlayerGraduated(player, 1);
                return;
            }
        }
    }
}

static void printPlayerStatus(void)
{
    puts("========================== PLAYER STATUS ==========================");
    for (int i = 0; i < player_nr; i++) {
        const void *player = players[i];
        int position = smmObj_getPlayerPosition(player);
        const void *node = smmdb_getData(LISTNO_NODE, position);
        if (smmObj_getPlayerLabDifficulty(player) > 0) {
            printf("%s at %d.%s(exp.), credit: %d, energy: %d\n",
                   smmObj_getPlayerName(player), position,
                   smmObj_getBoardNodeName(node), smmObj_getPlayerCredits(player),
                   smmObj_getPlayerEnergy(player));
        } else {
            printf("%s at %d.%s, credit: %d, energy: %d\n",
                   smmObj_getPlayerName(player), position,
                   smmObj_getBoardNodeName(node), smmObj_getPlayerCredits(player),
                   smmObj_getPlayerEnergy(player));
        }
    }
    puts("========================== PLAYER STATUS ==========================");
}

static smmGrade_e takeLecture(int playerIndex, const char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % 9);
    void *record = smmObj_genGrade(lectureName, grade, credit);
    if (record == NULL || smmdb_addTail(LISTNO_OFFSET_GRADE + playerIndex, record) != 0) {
        free(record);
        return (smmGrade_e)-1;
    }
    return grade;
}

static void actionNode(int playerIndex)
{
    void *player = players[playerIndex];
    int position = smmObj_getPlayerPosition(player);
    const void *node = smmdb_getData(LISTNO_NODE, position);
    smmNode_e type = smmObj_getNodeType(node);
    const char *name = smmObj_getBoardNodeName(node);

    switch (type) {
        case lecture: {
            char answer[64];
            int credit = smmObj_getNodeCredit(node);
            int cost = smmObj_getNodeEnergy(node);
            printf("   -> Lecture %s (credit:%d, energy:%d) starts! are you going to join? or drop? : ", name, credit, cost);
            if (!readLine(answer, sizeof(answer))) return;
            while (strcmp(answer, "join") != 0 && strcmp(answer, "drop") != 0) {
                printf("   -> invalid input! input \"drop\" or \"join\"!\n   -> Lecture %s (credit:%d, energy:%d) starts! are you going to join? or drop? : ", name, credit, cost);
                if (!readLine(answer, sizeof(answer))) return;
            }
            if (strcmp(answer, "drop") == 0) {
                printf("   -> Player %s drops the lecture %s!\n", smmObj_getPlayerName(player), name);
                break;
            }
            if (smmObj_getPlayerEnergy(player) < cost) {
                printf("   -> %s is too hungry to take the lecture %s (remained:%d, required:%d)\n",
                       smmObj_getPlayerName(player), name, smmObj_getPlayerEnergy(player), cost);
                break;
            }
            if (findGrade(playerIndex, name) != NULL) {
                printf("   -> %s has already taken the lecture %s!!\n", smmObj_getPlayerName(player), name);
                break;
            }
            smmGrade_e grade = takeLecture(playerIndex, name, credit);
            if ((int)grade < 0) {
                puts("[ERROR] failed to save the grade.");
                break;
            }
            smmObj_addPlayerEnergy(player, -cost);
            smmObj_addPlayerCredits(player, credit);
            printf("   -> %s successfully takes the lecture %s with grade %s (average : %.2f), remained energy : %d\n",
                   smmObj_getPlayerName(player), name, smmObj_getGradeName(grade),
                   calcTotalGrade(playerIndex), smmObj_getPlayerEnergy(player));
            break;
        }
        case restaurant: {
            int charge = smmObj_getNodeEnergy(node);
            smmObj_addPlayerEnergy(player, charge);
            printf("   -> Let's eat in %s and charge %d energies (remained energy : %d)\n",
                   name, charge, smmObj_getPlayerEnergy(player));
            break;
        }
        case laboratory: {
            int difficulty = smmObj_getPlayerLabDifficulty(player);
            if (difficulty <= 0) {
                puts("   -> This is not experiment time. You can go through this lab.");
                break;
            }
            int cost = smmObj_getNodeEnergy(node);
            printf("   -> Experiment time! Let's see if you can satisfy professor (threshold: %d)\n", difficulty);
            smmObj_addPlayerEnergy(player, -cost);
            int result = rolldie(playerIndex);
            printf("   -> Experiment result : %d, ", result);
            if (result >= difficulty) {
                printf("success! %s can exit this lab!\n", smmObj_getPlayerName(player));
                smmObj_setPlayerLabDifficulty(player, 0);
            } else {
                printf("fail T_T. %s needs more experiment......\n", smmObj_getPlayerName(player));
            }
            break;
        }
        case home:
            break;
        case gotoLab:
            smmObj_setPlayerPosition(player, lab_index);
            smmObj_setPlayerLabDifficulty(player, rand() % MAX_DIE + 1);
            printf("   -> OMG! This is experiment time!! Player %s goes to the lab.\n",
                   smmObj_getPlayerName(player));
            break;
        case foodChance: {
            printf("   -> %s gets a food chance! press any key to pick a food card:\n",
                   smmObj_getPlayerName(player));
            waitForKey("");
            int index = rand() % food_nr;
            const void *food = smmdb_getData(LISTNO_FOODCARD, index);
            int charge = smmObj_getFoodEnergy(food);
            smmObj_addPlayerEnergy(player, charge);
            printf("   -> %s picks %s and charges %d (remained energy : %d)\n",
                   smmObj_getPlayerName(player), smmObj_getFoodName(food), charge,
                   smmObj_getPlayerEnergy(player));
            break;
        }
        case festival: {
            printf("   -> %s participates to Snow Festival! press any key to pick a festival card:\n",
                   smmObj_getPlayerName(player));
            waitForKey("");
            const void *card = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
            printf("   -> MISSION : %s !!\n", smmObj_getFestivalText(card));
            waitForKey("   (Press any key when mission is ended.)\n");
            break;
        }
        default:
            break;
    }

    if (smmObj_isGraduated(player)) {
        printf("\n=======================================================================\n");
        printf("Congraturation!!!! %s graduates with credits %d (grade:%.2f)!\n",
               smmObj_getPlayerName(player), smmObj_getPlayerCredits(player),
               calcTotalGrade(playerIndex));
        printf("=======================================================================\n");
        printGrades(playerIndex);
    }
}

int main(void)
{
    srand((unsigned int)time(NULL));
    board_nr = food_nr = festival_nr = 0;
    if (!loadBoard() || !loadFoodCards() || !loadFestivalCards()) return 1;

    printf("\n                Sookmyung Marble !! Let's Graduate (total credit : %d)!!\n", GRADUATE_CREDIT);
    if (!readInteger("Input No. of players (1 ~ 10) : ", 1, MAX_PLAYER, &player_nr)) return 1;
    generatePlayers();

    turn = 0;
    while (isGraduated() < 0) {
        printPlayerStatus();
        printf("This is %s's turn ::::\n", smmObj_getPlayerName(players[turn]));
        if (smmObj_getPlayerLabDifficulty(players[turn]) == 0) {
            int result = rolldie(turn);
            printf("--> result : %d\n", result);
            goForward(turn, result);
        }
        actionNode(turn);
        turn = (turn + 1) % player_nr;
    }
    free(players);
    return 0;
}
