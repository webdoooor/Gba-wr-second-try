
#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

/* =========================================
   MECH ARENA 3DS
   Main Game Controller
   ========================================= */

typedef enum {
    SCREEN_HANGAR,
    SCREEN_BATTLE,
    SCREEN_SETTINGS
} GameScreen;

typedef struct {
    const char *name;
    int health;
    int speed;
    int damage;
    int abilityCooldown;
    const char *ability;
} Robot;

/* =========================================
   ROBOT ROSTER
   ========================================= */

static const Robot robots[] = {
    {"IRONCLAD", 120, 5, 25, 8, "FORTRESS"},
    {"SCORPION", 90,  9, 30, 6, "AMBUSH"},
    {"BASTION", 150, 3, 20, 10, "SHIELD"},
    {"RAVAGER", 110, 7, 35, 7, "BERSERK"},
    {"TITAN-X", 180, 2, 40, 12, "OVERLOAD"}
};

#define ROBOT_COUNT (sizeof(robots) / sizeof(robots[0]))

/* =========================================
   GAME STATE
   ========================================= */

typedef struct {
    GameScreen screen;

    int selectedRobot;
    int gold;

    int playerHP;
    int enemyHP;

    int playerX;
    int playerZ;

    int shotsFired;
    int kills;

    bool abilityActive;
    bool battleStarted;
} GameState;

/* =========================================
   INITIALIZATION
   ========================================= */

static void initGame(GameState *game)
{
    memset(game, 0, sizeof(GameState));

    game->screen = SCREEN_HANGAR;
    game->selectedRobot = 0;
    game->gold = 1000;

    game->playerHP = robots[0].health;
    game->enemyHP = 150;
}

/* =========================================
   HANGAR
   ========================================= */

static void drawHangar(const GameState *game)
{
    const Robot *robot = &robots[game->selectedRobot];

    consoleSelect(NULL);

    printf("\x1b[2J");
    printf("================================\n");
    printf("          MECH ARENA 3DS\n");
    printf("================================\n\n");

    printf("             HANGAR\n\n");

    printf(" ROBOT: %s\n\n", robot->name);

    printf(" HEALTH: %d\n", robot->health);
    printf(" SPEED:  %d\n", robot->speed);
    printf(" DAMAGE: %d\n", robot->damage);

    printf(" ABILITY: %s\n\n", robot->ability);

    printf(" GOLD: %d\n\n", game->gold);

    printf(" LEFT / RIGHT : CHANGE ROBOT\n");
    printf(" A             : ENTER BATTLE\n");
    printf(" X             : SETTINGS\n");
    printf(" START         : EXIT\n");
}

/* =========================================
   BATTLE SCREEN
   ========================================= */

static void drawBattle(const GameState *game)
{
    const Robot *robot = &robots[game->selectedRobot];

    printf("\x1b[2J");

    printf("================================\n");
    printf("           BATTLE MODE\n");
    printf("================================\n\n");

    printf(" ROBOT: %s\n", robot->name);
    printf(" ARENA: TEST FACILITY\n\n");

    printf(" PLAYER HP: %d / %d\n",
           game->playerHP, robot->health);

    printf(" ENEMY HP:  %d / 150\n\n",
           game->enemyHP);

    printf(" SHOTS FIRED: %d\n", game->shotsFired);
    printf(" KILLS: %d\n\n", game->kills);

    printf(" CIRCLE PAD : MOVE\n");
    printf(" A          : FIRE\n");
    printf(" X          : SPECIAL ABILITY\n");
    printf(" B          : HANGAR\n");
    printf(" START      : EXIT\n\n");

    printf(" ABILITY: %s\n",
           game->abilityActive ? "ACTIVE" : "READY");
}

/* =========================================
   SETTINGS
   ========================================= */

static void drawSettings(void)
{
    printf("\x1b[2J");

    printf("================================\n");
    printf("             SETTINGS\n");
    printf("================================\n\n");

    printf(" B : RETURN TO HANGAR\n");
}

/* =========================================
   ROBOT SELECTION
   ========================================= */

static void selectRobot(GameState *game, int direction)
{
    game->selectedRobot += direction;

    if (game->selectedRobot < 0)
        game->selectedRobot = ROBOT_COUNT - 1;

    if (game->selectedRobot >= ROBOT_COUNT)
        game->selectedRobot = 0;

    game->playerHP = robots[game->selectedRobot].health;
}

/* =========================================
   START BATTLE
   ========================================= */

static void startBattle(GameState *game)
{
    game->screen = SCREEN_BATTLE;

    game->playerHP = robots[game->selectedRobot].health;
    game->enemyHP = 150;

    game->shotsFired = 0;
    game->kills = 0;

    game->playerX = 0;
    game->playerZ = 0;

    game->abilityActive = false;
    game->battleStarted = true;
}

/* =========================================
   FIRE WEAPON
   ========================================= */

static void fireWeapon(GameState *game)
{
    const Robot *robot = &robots[game->selectedRobot];

    if (game->enemyHP > 0) {
        game->enemyHP -= robot->damage;

        if (game->enemyHP < 0)
            game->enemyHP = 0;

        game->shotsFired++;

        if (game->enemyHP == 0) {
            game->kills++;
            game->gold += 100;
        }
    }
}

/* =========================================
   SPECIAL ABILITY
   ========================================= */

static void activateAbility(GameState *game)
{
    if (!game->abilityActive) {
        game->abilityActive = true;
    }
}

/* =========================================
   BATTLE MOVEMENT
   ========================================= */

static void updateMovement(GameState *game, u32 held)
{
    if (held & KEY_DUP)
        game->playerZ--;

    if (held & KEY_DDOWN)
        game->playerZ++;

    if (held & KEY_DLEFT)
        game->playerX--;

    if (held & KEY_DRIGHT)
        game->playerX++;
}

/* =========================================
   MAIN
   ========================================= */

int main(void)
{
    gfxInitDefault();

    PrintConsole topScreen;
    PrintConsole bottomScreen;

    consoleInit(GFX_TOP, &topScreen);
    consoleInit(GFX_BOTTOM, &bottomScreen);

    GameState game;
    initGame(&game);

    bool redraw = true;

    while (aptMainLoop()) {

        hidScanInput();

        u32 down = hidKeysDown();
        u32 held = hidKeysHeld();

        if (down & KEY_START)
            break;

        switch (game.screen) {

        case SCREEN_HANGAR:

            if (down & KEY_LEFT)
                selectRobot(&game, -1);

            if (down & KEY_RIGHT)
                selectRobot(&game, 1);

            if (down & KEY_A)
                startBattle(&game);

            if (down & KEY_X)
                game.screen = SCREEN_SETTINGS;

            redraw = true;
            break;

        case SCREEN_BATTLE:

            updateMovement(&game, held);

            if (down & KEY_A)
                fireWeapon(&game);

            if (down & KEY_X)
                activateAbility(&game);

            if (down & KEY_B) {
                game.screen = SCREEN_HANGAR;
                game.abilityActive = false;
            }

            redraw = true;
            break;

        case SCREEN_SETTINGS:

            if (down & KEY_B)
                game.screen = SCREEN_HANGAR;

            redraw = true;
            break;
        }

        if (redraw) {
            consoleSelect(&topScreen);

            switch (game.screen) {
            case SCREEN_HANGAR:
                drawHangar(&game);
                break;

            case SCREEN_BATTLE:
                drawBattle(&game);
                break;

            case SCREEN_SETTINGS:
                drawSettings();
                break;
            }

            consoleSelect(&bottomScreen);
            printf("\x1b[2J");
            printf("MECH ARENA 3DS\n");
            printf("----------------\n");
            printf("SYSTEM ONLINE\n");
            printf("ROBOT %d/%d\n",
                   game.selectedRobot + 1,
                   (int)ROBOT_COUNT);

            gfxFlushBuffers();
            gfxSwapBuffers();
            gspWaitForVBlank();

            redraw = false;
        }
    }

    gfxExit();

    return 0;
}
