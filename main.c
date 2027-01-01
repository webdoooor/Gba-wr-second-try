
#include <3ds.h>
#include <stdio.h>

#include "game.h"
#include "graphics.h"

/* UI functions */
void uiDrawHangar(const GameState *game);
void uiDrawSettings(void);
void uiDrawBattle(const GameState *game);

/* Effects functions */
void effectsInit(void);
void effectsFire(float x, float y, float z,
                 float tx, float ty, float tz);
void effectsUpdate(void);

int effectsGetProjectileCount(void);
bool effectsGetProjectile(int index,
                          float *x, float *y, float *z);

int effectsGetExplosionCount(void);
bool effectsGetExplosion(int index,
                         float *x, float *y, float *z,
                         float *size);

/* Game state */
static GameState game;

static Camera3D camera;
static Arena3D arena = {20.0f, 20.0f, 1.0f};

static MechModel playerMech;
static MechModel enemyMech;

/* =========================================
   MOVEMENT INPUT
   ========================================= */

static u32 getMovementInput(u32 held)
{
    u32 movement = 0;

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
   ROBOT SYNCHRONIZATION
   ========================================= */

static void synchronizeRobots(void)
{
    playerMech.x = (float)game.playerX;
    playerMech.y = 0.0f;
    playerMech.z = (float)game.playerZ;

    playerMech.rotation = 0.0f;
    playerMech.animationPhase = (float)game.animationTick * 0.12f;
    playerMech.moveAmount = 1.0f;
    playerMech.recoil = (game.weaponCooldown > 12) ? 1.0f : 0.0f;
    playerMech.scale = 1.0f;
    playerMech.health = (float)game.playerHP;
    playerMech.modelType = game.selectedRobot;

    enemyMech.x = (float)game.enemyX;
    enemyMech.y = 0.0f;
    enemyMech.z = (float)game.enemyZ;

    enemyMech.rotation = 0.0f;
    enemyMech.animationPhase = (float)game.animationTick * 0.09f + 1.0f;
    enemyMech.moveAmount = 0.65f;
    enemyMech.recoil = 0.0f;
    enemyMech.scale = 0.85f;
    enemyMech.health = (float)game.enemyHP;
    enemyMech.modelType = 1;

    cameraUpdate(&camera, &playerMech);
}

/* =========================================
   DRAW WEAPON EFFECTS
   ========================================= */

static void drawWeaponEffects(void)
{
    float x, y, z;
    float size;

    int projectileCount = effectsGetProjectileCount();

    for (int i = 0; i < projectileCount; i++) {
        if (effectsGetProjectile(i, &x, &y, &z)) {
            graphicsDrawProjectile(x, y, z);
        }
    }

    int explosionCount = effectsGetExplosionCount();

    for (int i = 0; i < explosionCount; i++) {
        if (effectsGetExplosion(i, &x, &y, &z, &size)) {
            graphicsDrawExplosion(x, y, z, size);
        }
    }
}

/* =========================================
   MAIN
   ========================================= */

int main(void)
{
    gfxInitDefault();
    consoleInit(GFX_BOTTOM, NULL);

    initGame(&game);
    effectsInit();

    if (!graphicsInit()) {
        printf("GRAPHICS INITIALIZATION FAILED\n");
        gfxExit();
        return 1;
    }

    cameraInit(&camera);
    synchronizeRobots();

    while (aptMainLoop()) {
        hidScanInput();

        u32 held = hidKeysHeld();
        u32 pressed = hidKeysDown();

        if (pressed & KEY_START)
            break;

        /* HANGAR */

        if (game.screen == SCREEN_HANGAR) {
            if (pressed & KEY_LEFT)
                selectRobot(&game, -1);

            if (pressed & KEY_RIGHT)
                selectRobot(&game, 1);

            if (pressed & KEY_A) {
                startBattle(&game);
                effectsInit();
            }

            if (pressed & KEY_X)
                game.screen = SCREEN_SETTINGS;
        }

        /* SETTINGS */

        else if (game.screen == SCREEN_SETTINGS) {
            if (pressed & KEY_B)
                game.screen = SCREEN_HANGAR;
        }

        /* BATTLE */

        else if (game.screen == SCREEN_BATTLE) {
            if (pressed & KEY_B)
                game.screen = SCREEN_HANGAR;

            if (game.playerHP > 0 && game.enemyHP > 0) {

                if (pressed & KEY_Y)
                    game.weaponSlot = (game.weaponSlot + 1) & 1;

                if ((pressed & KEY_A) && game.weaponCooldown == 0) {
                    effectsFire(
                        (float)game.playerX,
                        1.2f,
                        (float)game.playerZ - 0.8f,
                        (float)game.enemyX,
                        1.0f,
                        (float)game.enemyZ
                    );
                    fireWeapon(&game);
                }

                if (pressed & KEY_X) {
                    game.abilityActive = !game.abilityActive;
                    if (game.abilityActive) game.abilityTimer = 180;
                }

                if (game.weaponCooldown > 0) game.weaponCooldown--;
                if (game.abilityTimer > 0 && --game.abilityTimer == 0)
                    game.abilityActive = false;
                game.animationTick++;

                updateMovement(
                    &game,
                    getMovementInput(held)
                );

                updateEnemy(&game);
            }

            effectsUpdate();
        }

        synchronizeRobots();

        /* Interface */

        if (game.screen == SCREEN_HANGAR)
            uiDrawHangar(&game);

        else if (game.screen == SCREEN_SETTINGS)
            uiDrawSettings();

        else if (game.screen == SCREEN_BATTLE)
            uiDrawBattle(&game);

        /* 3D WORLD */

        if (game.screen == SCREEN_BATTLE) {
            graphicsBeginFrame();

            graphicsDrawArena(&arena);

            if (game.enemyHP > 0)
                graphicsDrawMech(&enemyMech);

            graphicsDrawMech(&playerMech);

            drawWeaponEffects();

            graphicsEndFrame();
        }

        gspWaitForVBlank();
    }

    graphicsExit();
    gfxExit();

    return 0;
}
