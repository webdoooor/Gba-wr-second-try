
#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "graphics.h"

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
    const char *ability;
} Robot;

static const Robot robots[] = {
    {"IRONCLAD", 120, 5, 25, "FORTRESS"},
    {"SCORPION", 90, 9, 30, "AMBUSH"},
    {"BASTION", 150, 3, 20, "SHIELD"},
    {"RAVAGER", 110, 7, 35, "BERSERK"},
    {"TITAN-X", 180, 2, 40, "OVERLOAD"}
};

#define ROBOT_COUNT 5

typedef struct {
    GameScreen screen;
    int selectedRobot;
    int gold;
    int playerHP;
    int enemyHP;
    int shotsFired;
    int kills;
    int playerX;
    int playerZ;
    bool abilityActive;
} GameState;

static Arena3D arena = {20.0f, 20.0f, 2.0f};
static MechModel playerMech;
static Camera3D camera;

static void initGame(GameState *g)
{
    memset(g, 0, sizeof(*g));
    g->screen = SCREEN_HANGAR;
    g->gold = 1000;
    g->playerHP = robots[0].health;

    cameraInit(&camera);
}

static void selectRobot(GameState *g, int direction)
{
    g->selectedRobot += direction;

    if (g->selectedRobot < 0)
        g->selectedRobot = ROBOT_COUNT - 1;

    if (g->selectedRobot >= ROBOT_COUNT)
        g->selectedRobot = 0;

    g->playerHP = robots[g->selectedRobot].health;
}

static void startBattle(GameState *g)
{
    g->screen = SCREEN_BATTLE;
    g->playerHP = robots[g->selectedRobot].health;
    g->enemyHP = 150;
    g->shotsFired = 0;
    g->kills = 0;
    g->playerX = 0;
    g->playerZ = 0;
    g->abilityActive = false;

    memset(&playerMech, 0, sizeof(playerMech));

    playerMech.scale = 1.0f;
    playerMech.health = (float)g->playerHP;
    playerMech.modelType = g->selectedRobot;

    cameraInit(&camera);
}

static void fireWeapon(GameState *g)
{
    if (g->enemyHP <= 0)
        return;

    g->enemyHP -= robots[g->selectedRobot].damage;

    if (g->enemyHP < 0)
        g->enemyHP = 0;

    g->shotsFired++;

    if (g->enemyHP == 0) {
        g->kills++;
        g->gold += 100;
    }
}

static void updateMovement(GameState *g, u32 held)
{
    float speed = robots[g->selectedRobot].speed * 0.012f;

    if (held & KEY_DUP)
        g->playerZ--;

    if (held & KEY_DDOWN)
        g->playerZ++;

    if (held & KEY_DLEFT)
        g->playerX--;

    if (held & KEY_DRIGHT)
        g->playerX++;

    playerMech.x = g->playerX * speed;
    playerMech.z = g->playerZ * speed;
    playerMech.health = (float)g->playerHP;

    cameraUpdate(&camera, &playerMech);
}

static void drawHangar(const GameState *g)
{
    const Robot *r = &robots[g->selectedRobot];

    printf("\x1b[2J");
    printf("================================\n");
    printf("          MECH ARENA 3DS\n");
    printf("================================\n\n");
    printf("             HANGAR\n\n");
    printf(" ROBOT: %s\n\n", r->name);
    printf(" HEALTH: %d\n", r->health);
    printf(" SPEED:  %d\n", r->speed);
    printf(" DAMAGE: %d\n", r->damage);
    printf(" ABILITY: %s\n\n", r->ability);
    printf(" GOLD: %d\n\n", g->gold);
    printf(" LEFT / RIGHT : CHANGE ROBOT\n");
    printf(" A             : BATTLE\n");
    printf(" X             : SETTINGS\n");
    printf(" START         : EXIT\n");
}

static void drawBattle(const GameState *g)
{
    printf("\x1b[2J");
    printf("================================\n");
    printf("            BATTLE\n");
    printf("================================\n\n");

    printf(" ROBOT: %s\n", robots[g->selectedRobot].name);
    printf(" PLAYER HP: %d\n", g->playerHP);
    printf(" ENEMY HP: %d\n\n", g->enemyHP);
    printf(" SHOTS: %d\n", g->shotsFired);
    printf(" KILLS: %d\n\n", g->kills);

    printf(" D-PAD : MOVE\n");
    printf(" A     : FIRE\n");
    printf(" X     : ABILITY\n");
    printf(" B     : HANGAR\n");
    printf(" START : EXIT\n");

    printf("\n ABILITY: %s\n",
        g->abilityActive ? "ACTIVE" : "READY");
}

static void drawSettings(void)
{
    printf("\x1b[2J");
    printf("================================\n");
    printf("             SETTINGS\n");
    printf("================================\n\n");
    printf(" B : RETURN TO HANGAR\n");
}

int main(void)
{
    gfxInitDefault();

    PrintConsole topScreen;
    PrintConsole bottomScreen;

    consoleInit(GFX_TOP, &topScreen);
    consoleInit(GFX_BOTTOM, &bottomScreen);

    GameState game;
    initGame(&game);

    bool graphicsReady = graphicsInit();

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

            break;

        case SCREEN_BATTLE:

            updateMovement(&game, held);

            if (down & KEY_A)
                fireWeapon(&game);

            if (down & KEY_X)
                game.abilityActive = !game.abilityActive;

            if (down & KEY_B) {
                game.screen = SCREEN_HANGAR;
                game.abilityActive = false;
            }

            break;

        case SCREEN_SETTINGS:

            if (down & KEY_B)
                game.screen = SCREEN_HANGAR;

            break;
        }

        if (game.screen == SCREEN_BATTLE && graphicsReady) {

            consoleSelect(&bottomScreen);
            drawBattle(&game);

            graphicsBeginFrame();
            graphicsDrawArena(&arena);
            graphicsDrawMech(&playerMech);
            graphicsEndFrame();

        } else {

            consoleSelect(&topScreen);

            if (game.screen == SCREEN_HANGAR)
                drawHangar(&game);
            else if (game.screen == SCREEN_SETTINGS)
                drawSettings();
            else
                drawBattle(&game);

            consoleSelect(&bottomScreen);
            printf("\x1b[2J");
            printf("MECH ARENA 3DS\n");
            printf("----------------\n");
            printf("SYSTEM ONLINE\n");
            printf("ROBOT %d/%d\n",
                   game.selectedRobot + 1,
                   ROBOT_COUNT);

            gfxFlushBuffers();
            gfxSwapBuffers();
            gspWaitForVBlank();
        }
    }

    if (graphicsReady)
        graphicsExit();

    gfxExit();
    return 0;
}
