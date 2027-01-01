#include <3ds.h>
#include <stdio.h>
#include "game.h"
#include "graphics.h"

static GameState game;
static Camera3D camera;
static Arena3D arena = {20.0f, 20.0f, 1.0f};
static MechModel playerMech;

static u32 getMovementInput(u32 held)
{
    u32 movement = 0;

    if (held & KEY_UP)    movement |= (1u << 4);
    if (held & KEY_DOWN)  movement |= (1u << 5);
    if (held & KEY_LEFT)  movement |= (1u << 6);
    if (held & KEY_RIGHT) movement |= (1u << 7);

    return movement;
}

static void synchronizePlayer(void)
{
    playerMech.x = (float)game.playerX;
    playerMech.z = (float)game.playerZ;
    playerMech.y = 0.0f;
    playerMech.rotation = 0.0f;
    playerMech.scale = 1.0f;
    playerMech.health = (float)game.playerHP;
    playerMech.modelType = game.selectedRobot;

    cameraUpdate(&camera, &playerMech);
}

int main(void)
{
    gfxInitDefault();
    consoleInit(GFX_BOTTOM, NULL);

    initGame(&game);

    if (!graphicsInit()) {
        printf("Graphics initialization failed.\n");
        gfxExit();
        return 1;
    }

    cameraInit(&camera);
    synchronizePlayer();

    while (aptMainLoop()) {
        hidScanInput();

        u32 held = hidKeysHeld();
        u32 pressed = hidKeysDown();

        if (pressed & KEY_START)
            break;

        if (game.screen == SCREEN_HANGAR) {
            if (pressed & KEY_LEFT)
                selectRobot(&game, -1);

            if (pressed & KEY_RIGHT)
                selectRobot(&game, 1);

            if (pressed & KEY_A)
                startBattle(&game);

            if (pressed & KEY_X)
                game.screen = SCREEN_SETTINGS;
        }
        else if (game.screen == SCREEN_SETTINGS) {
            if (pressed & KEY_B)
                game.screen = SCREEN_HANGAR;
        }
        else if (game.screen == SCREEN_BATTLE) {
            if (pressed & KEY_B)
                game.screen = SCREEN_HANGAR;

            if (pressed & KEY_A)
                fireWeapon(&game);

            if (pressed & KEY_X)
                game.abilityActive = !game.abilityActive;

            if (game.playerHP > 0 && game.enemyHP > 0) {
                updateMovement(&game, getMovementInput(held));
                updateEnemy(&game);
            }
        }

        synchronizePlayer();

        printf("\x1b[2J");

        if (game.screen == SCREEN_HANGAR) {
            printf("       MECH ARENA 3DS\n\n");
            printf("       ROBOT HANGAR\n\n");
            printf(" ROBOT: %s\n", robots[game.selectedRobot].name);
            printf(" HP: %d\n", robots[game.selectedRobot].health);
            printf(" DAMAGE: %d\n", robots[game.selectedRobot].damage);
            printf(" SPEED: %d\n", robots[game.selectedRobot].speed);
            printf(" ABILITY: %s\n\n", robots[game.selectedRobot].ability);
            printf(" LEFT/RIGHT - SELECT\n");
            printf(" A - BATTLE\n");
            printf(" X - SETTINGS\n");
        }
        else if (game.screen == SCREEN_SETTINGS) {
            printf("       SETTINGS\n\n");
            printf(" B - BACK\n");
        }
        else {
            printf("       MECH ARENA 3DS\n\n");
            printf(" PLAYER HP: %d\n", game.playerHP);
            printf(" ENEMY HP: %d\n", game.enemyHP);
            printf(" SHOTS: %d\n", game.shotsFired);
            printf(" KILLS: %d\n", game.kills);
            printf(" GOLD: %d\n\n", game.gold);

            if (game.enemyHP <= 0)
                printf(" ENEMY DEFEATED!\n");
            else if (game.playerHP <= 0)
                printf(" YOUR MECH WAS DEFEATED!\n");
            else
                printf(" BATTLE IN PROGRESS\n");

            printf("\n D-PAD - MOVE\n");
            printf(" A - FIRE\n");
            printf(" X - ABILITY\n");
            printf(" B - HANGAR\n");
        }

        if (game.screen == SCREEN_BATTLE) {
            graphicsBeginFrame();
            graphicsDrawArena(&arena);
            graphicsDrawMech(&playerMech);
            graphicsEndFrame();
        }

        gspWaitForVBlank();
    }

    graphicsExit();
    gfxExit();

    return 0;
}
