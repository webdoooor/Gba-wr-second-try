#include <3ds.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "graphics.h"
#include "game.h"

/* =========================================
   MECH ARENA 3DS
   MAIN GAME CONTROLLER
   ========================================= */

static Arena3D arena = {
    20.0f,
    20.0f,
    2.0f
};

static MechModel playerMech;
static Camera3D camera;

/* =========================================
   ROBOT INITIALIZATION
   ========================================= */

static void initializePlayerMech(const GameState *game)
{
    memset(&playerMech, 0, sizeof(playerMech));

    playerMech.scale = 1.0f;
    playerMech.health = (float)game->playerHP;
    playerMech.modelType = game->selectedRobot;

    cameraInit(&camera);
    cameraUpdate(&camera, &playerMech);
}

/* =========================================
   MOVEMENT INPUT
   ========================================= */

static u32 getMovementInput(u32 held)
{
    u32 movement = 0;

    /*
       Convert 3DS controls into the direction
       bits expected by game.c.
    */

    if (held & KEY_UP)
        movement |= (1u << 4);

    if (held & KEY_DOWN)
        movement |= (1u << 5);

    if (held & KEY_LEFT)
        movement |= (1u << 6);

    if (held & KEY_RIGHT)
        movement |= (1u << 7);

    return movement;
}

/* =========================================
   MOVEMENT SYNCHRONIZATION
   ========================================= */

static void synchronizePlayer(const GameState *game)
{
    float speed =
        robots[game->selectedRobot].speed * 0.012f;

    playerMech.x = game->playerX * speed;
    playerMech.z = game->playerZ * speed;
    playerMech.health = (float)game->playerHP;
    playerMech.modelType = game->selectedRobot;

    cameraUpdate(&camera, &playerMech);
}

/* =========================================
   HANGAR SCREEN
   ========================================= */

static void drawHangar(const GameState *game)
{
    const Robot *robot =
        &robots[game->selectedRobot];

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
    printf(" A             : BATTLE\n");
    printf(" X             : SETTINGS\n");
    printf(" START         : EXIT\n");
}

/* =========================================
   BATTLE SCREEN
   ========================================= */

static void drawBattle(const GameState *game)
{
    printf("\x1b[2J");

    printf("================================\n");
    printf("             BATTLE\n");
    printf("================================\n\n");

    printf(" ROBOT: %s\n",
        robots[game->selectedRobot].name);

    printf(" PLAYER HP: %d\n", game->playerHP);
    printf(" ENEMY HP: %d\n\n", game->enemyHP);

    printf(" SHOTS: %d\n", game->shotsFired);
    printf(" KILLS: %d\n\n", game->kills);

    printf(" D-PAD : MOVE\n");
    printf(" A     : FIRE\n");
    printf(" X     : ABILITY\n");
    printf(" B     : HANGAR\n");
    printf(" START : EXIT\n\n");

    printf(" ABILITY: %s\n",
        game->abilityActive ? "ACTIVE" : "READY");

    if (game->enemyHP <= 0)
        printf("\n ENEMY DEFEATED!\n");
}

/* =========================================
   SETTINGS SCREEN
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
   BOTTOM SCREEN STATUS
   ========================================= */

static void drawStatus(const GameState *game)
{
    printf("\x1b[2J");

    printf("MECH ARENA 3DS\n");
    printf("----------------\n");

    printf("SYSTEM ONLINE\n");
    printf("ROBOT %d/%d\n",
        game->selectedRobot + 1,
        ROBOT_COUNT);

    printf("GOLD: %d\n", game->gold);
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

            if (down & KEY_A) {
                startBattle(&game);
                initializePlayerMech(&game);
            }

            if (down & KEY_X)
                game.screen = SCREEN_SETTINGS;

            break;

        case SCREEN_BATTLE:

            updateMovement(
                &game,
                getMovementInput(held)
            );

            synchronizePlayer(&game);

            if (down & KEY_A)
                fireWeapon(&game);

            if (down & KEY_X)
                game.abilityActive =
                    !game.abilityActive;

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

        /* =================================
           3D BATTLE RENDERING
           ================================= */

        if (game.screen == SCREEN_BATTLE &&
            graphicsReady) {

            consoleSelect(&bottomScreen);
            drawBattle(&game);

            graphicsBeginFrame();

            graphicsDrawArena(&arena);
            graphicsDrawMech(&playerMech);

            graphicsEndFrame();

        } else {

            /* Top screen interface */

            consoleSelect(&topScreen);

            if (game.screen == SCREEN_HANGAR)
                drawHangar(&game);

            else if (game.screen == SCREEN_SETTINGS)
                drawSettings();

            else
                drawBattle(&game);

            /* Bottom screen status */

            consoleSelect(&bottomScreen);
            drawStatus(&game);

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
