#include "game.h"
#include <stdlib.h>

const Robot robots[ROBOT_COUNT] = {
    {"IRONCLAD",120,5,25,"FORTRESS"},
    {"SCORPION",90,9,30,"AMBUSH"},
    {"BASTION",150,3,20,"SHIELD"},
    {"RAVAGER",110,7,35,"BERSERK"},
    {"TITAN-X",180,2,40,"OVERLOAD"}
};

void initGame(GameState *game)
{
    *game = (GameState){0};
    game->screen = SCREEN_HANGAR;
    game->gold = 1000;
    game->playerHP = robots[0].health;
}

void selectRobot(GameState *game, int direction)
{
    game->selectedRobot += direction;

    if (game->selectedRobot < 0)
        game->selectedRobot = ROBOT_COUNT - 1;

    if (game->selectedRobot >= ROBOT_COUNT)
        game->selectedRobot = 0;

    game->playerHP = robots[game->selectedRobot].health;
}

void startBattle(GameState *game)
{
    game->screen = SCREEN_BATTLE;
    game->playerHP = robots[game->selectedRobot].health;
    game->enemyHP = 150;

    game->shotsFired = 0;
    game->kills = 0;

    game->playerX = 0;
    game->playerZ = 0;

    game->enemyX = 5;
    game->enemyZ = 5;
    game->enemyAttackTimer = 0;

    game->abilityActive = false;
}

void fireWeapon(GameState *game)
{
    if (game->enemyHP <= 0)
        return;

    game->enemyHP -= robots[game->selectedRobot].damage;

    if (game->enemyHP < 0)
        game->enemyHP = 0;

    game->shotsFired++;

    if (game->enemyHP == 0) {
        game->kills++;
        game->gold += 100;
    }
}

void updateMovement(GameState *game, uint32_t held)
{
    if (held & (1u << 4))
        game->playerZ--;

    if (held & (1u << 5))
        game->playerZ++;

    if (held & (1u << 6))
        game->playerX--;

    if (held & (1u << 7))
        game->playerX++;
}

void updateEnemy(GameState *game)
{
    if (game->screen != SCREEN_BATTLE ||
        game->enemyHP <= 0 ||
        game->playerHP <= 0)
        return;

    int dx = game->playerX - game->enemyX;
    int dz = game->playerZ - game->enemyZ;

    if (dx > 0)
        game->enemyX++;
    else if (dx < 0)
        game->enemyX--;

    if (dz > 0)
        game->enemyZ++;
    else if (dz < 0)
        game->enemyZ--;

    if (abs(dx) + abs(dz) <= 1) {
        game->enemyAttackTimer++;

        if (game->enemyAttackTimer >= 60) {
            game->playerHP -= 10;

            if (game->playerHP < 0)
                game->playerHP = 0;

            game->enemyAttackTimer = 0;
        }
    } else {
        game->enemyAttackTimer = 0;
    }
}
