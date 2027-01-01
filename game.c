#include "game.h"
#include <stdlib.h>

/* =========================================
   GAME CONFIGURATION
   ========================================= */

#define ENEMY_MAX_HP 150
#define ENEMY_ATTACK_INTERVAL 60
#define PLAYER_MOVE_INTERVAL 5
#define ENEMY_MOVE_INTERVAL 12
#define PLAYER_FIRE_INTERVAL 20

#define ARENA_LIMIT 9

/* =========================================
   ROBOT DATABASE
   ========================================= */

const Robot robots[ROBOT_COUNT] = {
    {"IRONCLAD", 120, 5, 25, "FORTRESS"},
    {"SCORPION", 90, 9, 30, "AMBUSH"},
    {"BASTION", 150, 3, 20, "SHIELD"},
    {"RAVAGER", 110, 7, 35, "BERSERK"},
    {"TITAN-X", 180, 2, 40, "OVERLOAD"}
};

/* =========================================
   GAME TIMERS
   ========================================= */

static int playerMoveTimer = 0;
static int enemyMoveTimer = 0;
static int playerFireTimer = 0;
static int abilityTimer = 0;

/* =========================================
   INITIALIZATION
   ========================================= */

void initGame(GameState *game)
{
    if (!game)
        return;

    *game = (GameState){0};

    game->screen = SCREEN_HANGAR;
    game->selectedRobot = 0;
    game->gold = 1000;

    game->playerHP = robots[0].health;

    playerMoveTimer = 0;
    enemyMoveTimer = 0;
    playerFireTimer = 0;
    abilityTimer = 0;
}

/* =========================================
   ROBOT SELECTION
   ========================================= */

void selectRobot(GameState *game, int direction)
{
    if (!game || game->screen != SCREEN_HANGAR)
        return;

    game->selectedRobot += direction;

    if (game->selectedRobot < 0)
        game->selectedRobot = ROBOT_COUNT - 1;

    if (game->selectedRobot >= ROBOT_COUNT)
        game->selectedRobot = 0;

    game->playerHP =
        robots[game->selectedRobot].health;
}

/* =========================================
   START BATTLE
   ========================================= */

void startBattle(GameState *game)
{
    if (!game)
        return;

    game->screen = SCREEN_BATTLE;

    game->playerHP =
        robots[game->selectedRobot].health;

    game->enemyHP = ENEMY_MAX_HP;

    game->shotsFired = 0;
    game->kills = 0;

    game->playerX = 0;
    game->playerZ = 0;

    game->enemyX = 5;
    game->enemyZ = 5;

    game->enemyAttackTimer = 0;
    game->abilityActive = false;

    playerMoveTimer = 0;
    enemyMoveTimer = 0;
    playerFireTimer = 0;
    abilityTimer = 0;
}

/* =========================================
   WEAPON SYSTEM
   ========================================= */

void fireWeapon(GameState *game)
{
    if (!game)
        return;

    if (game->screen != SCREEN_BATTLE)
        return;

    if (game->enemyHP <= 0 ||
        game->playerHP <= 0)
        return;

    if (playerFireTimer > 0)
        return;

    const Robot *robot =
        &robots[game->selectedRobot];

    int damage = robot->damage;

    if (game->abilityActive) {
        switch (game->selectedRobot) {
        case 0:
            damage += 10;
            break;

        case 1:
            damage += 15;
            break;

        case 2:
            damage += 5;
            break;

        case 3:
            damage += 20;
            break;

        case 4:
            damage += 25;
            break;

        default:
            break;
        }
    }

    game->enemyHP -= damage;

    if (game->enemyHP < 0)
        game->enemyHP = 0;

    game->shotsFired++;

    playerFireTimer = PLAYER_FIRE_INTERVAL;

    if (game->enemyHP == 0) {
        game->kills++;
        game->gold += 100;
    }
}

/* =========================================
   PLAYER MOVEMENT
   ========================================= */

void updateMovement(GameState *game, uint32_t held)
{
    if (!game)
        return;

    if (game->screen != SCREEN_BATTLE)
        return;

    if (game->playerHP <= 0)
        return;

    if (playerMoveTimer > 0) {
        playerMoveTimer--;
        return;
    }

    int moveX = 0;
    int moveZ = 0;

    if (held & (1u << 4))
        moveZ--;

    if (held & (1u << 5))
        moveZ++;

    if (held & (1u << 6))
        moveX--;

    if (held & (1u << 7))
        moveX++;

    if (moveX == 0 && moveZ == 0)
        return;

    if (moveX != 0 && moveZ != 0) {
        moveX = (moveX > 0) ? 1 : -1;
        moveZ = (moveZ > 0) ? 1 : -1;
    }

    int newX = game->playerX + moveX;
    int newZ = game->playerZ + moveZ;

    if (newX < -ARENA_LIMIT)
        newX = -ARENA_LIMIT;

    if (newX > ARENA_LIMIT)
        newX = ARENA_LIMIT;

    if (newZ < -ARENA_LIMIT)
        newZ = -ARENA_LIMIT;

    if (newZ > ARENA_LIMIT)
        newZ = ARENA_LIMIT;

    game->playerX = newX;
    game->playerZ = newZ;

    playerMoveTimer = PLAYER_MOVE_INTERVAL;
}

/* =========================================
   ENEMY AI
   ========================================= */

void updateEnemy(GameState *game)
{
    if (!game)
        return;

    if (game->screen != SCREEN_BATTLE)
        return;

    if (game->enemyHP <= 0 ||
        game->playerHP <= 0)
        return;

    int dx = game->playerX - game->enemyX;
    int dz = game->playerZ - game->enemyZ;

    int distance = abs(dx) + abs(dz);

    /* Enemy movement */

    if (distance > 2) {

        if (enemyMoveTimer > 0) {
            enemyMoveTimer--;
        }
        else {
            if (abs(dx) >= abs(dz)) {
                if (dx > 0)
                    game->enemyX++;
                else if (dx < 0)
                    game->enemyX--;
            }
            else {
                if (dz > 0)
                    game->enemyZ++;
                else if (dz < 0)
                    game->enemyZ--;
            }

            enemyMoveTimer = ENEMY_MOVE_INTERVAL;
        }
    }

    /* Enemy attack */

    dx = game->playerX - game->enemyX;
    dz = game->playerZ - game->enemyZ;

    distance = abs(dx) + abs(dz);

    if (distance <= 2) {

        game->enemyAttackTimer++;

        if (game->enemyAttackTimer >=
            ENEMY_ATTACK_INTERVAL) {

            int damage = 10;

            if (game->abilityActive &&
                game->selectedRobot == 2) {
                damage = 5;
            }

            game->playerHP -= damage;

            if (game->playerHP < 0)
                game->playerHP = 0;

            game->enemyAttackTimer = 0;
        }
    }
    else {
        game->enemyAttackTimer = 0;
    }
}

/* =========================================
   UPDATE GAME TIMERS
   ========================================= */

void gameUpdateTimers(void)
{
    if (playerFireTimer > 0)
        playerFireTimer--;

    if (abilityTimer > 0)
        abilityTimer--;
}

/* =========================================
   ABILITY ACTIVATION
   ========================================= */

void gameActivateAbility(GameState *game)
{
    if (!game)
        return;

    if (game->screen != SCREEN_BATTLE)
        return;

    if (game->playerHP <= 0)
        return;

    if (abilityTimer > 0)
        return;

    game->abilityActive = !game->abilityActive;

    abilityTimer = 180;
}
