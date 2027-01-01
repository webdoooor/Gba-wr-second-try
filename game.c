#include "game.h"
#include <stdlib.h>

#define ARENA_LIMIT 9
#define ENEMY_MAX_HP 180
#define PLAYER_MOVE_DELAY 5
#define ENEMY_MOVE_DELAY 13
#define WEAPON_COOLDOWN 18
#define ABILITY_DURATION 180
#define ABILITY_RECHARGE 300

const Robot robots[ROBOT_COUNT] = {
    {"IRONCLAD", 130, 5, 25, "FORTRESS"},
    {"SCORPION", 95, 9, 30, "AMBUSH"},
    {"BASTION", 165, 3, 21, "SHIELD"},
    {"RAVAGER", 115, 7, 34, "BERSERK"},
    {"TITAN-X", 190, 2, 40, "OVERLOAD"}
};

void initGame(GameState *game)
{
    if (!game) return;
    *game = (GameState){0};
    game->screen = SCREEN_HANGAR;
    game->gold = 1000;
    game->playerHP = robots[0].health;
}

void selectRobot(GameState *game, int direction)
{
    if (!game || game->screen != SCREEN_HANGAR) return;
    game->selectedRobot = (game->selectedRobot + direction + ROBOT_COUNT) % ROBOT_COUNT;
    game->playerHP = robots[game->selectedRobot].health;
}

void startBattle(GameState *game)
{
    if (!game) return;
    game->screen = SCREEN_BATTLE;
    game->playerHP = robots[game->selectedRobot].health;
    game->enemyHP = ENEMY_MAX_HP;
    game->shotsFired = 0;
    game->kills = 0;
    game->playerX = 0; game->playerZ = 0;
    game->enemyX = 6; game->enemyZ = -5;
    game->enemyAttackTimer = 0;
    game->abilityActive = false;
    game->weaponSlot = 0;
    game->playerMoveTimer = 0;
    game->enemyMoveTimer = 0;
    game->weaponCooldown = 0;
    game->abilityTimer = 0;
    game->animationTick = 0;
}

void fireWeapon(GameState *game)
{
    if (!game || game->screen != SCREEN_BATTLE || game->playerHP <= 0 || game->enemyHP <= 0 || game->weaponCooldown > 0)
        return;

    static const int slotDamage[2][ROBOT_COUNT] = {
        {18, 22, 15, 24, 28},
        {12, 16, 20, 18, 25}
    };
    int damage = slotDamage[game->weaponSlot & 1][game->selectedRobot];
    if (game->abilityActive) damage = damage * 3 / 2;
    game->enemyHP -= damage;
    if (game->enemyHP < 0) game->enemyHP = 0;
    game->shotsFired++;
    game->weaponCooldown = WEAPON_COOLDOWN;
    if (game->enemyHP == 0) {
        game->kills++;
        game->gold += 150;
    }
}

void updateMovement(GameState *game, uint32_t held)
{
    if (!game || game->screen != SCREEN_BATTLE || game->playerHP <= 0) return;
    if (game->playerMoveTimer > 0) { game->playerMoveTimer--; return; }
    int dx = 0, dz = 0;
    if (held & (1u << 4)) dz--;
    if (held & (1u << 5)) dz++;
    if (held & (1u << 6)) dx--;
    if (held & (1u << 7)) dx++;
    if (!dx && !dz) return;
    int nx = game->playerX + dx, nz = game->playerZ + dz;
    if (nx < -ARENA_LIMIT) nx = -ARENA_LIMIT;
    if (nx > ARENA_LIMIT) nx = ARENA_LIMIT;
    if (nz < -ARENA_LIMIT) nz = -ARENA_LIMIT;
    if (nz > ARENA_LIMIT) nz = ARENA_LIMIT;
    game->playerX = nx; game->playerZ = nz;
    game->playerMoveTimer = PLAYER_MOVE_DELAY;
}

void updateEnemy(GameState *game)
{
    if (!game || game->screen != SCREEN_BATTLE || game->enemyHP <= 0 || game->playerHP <= 0) return;
    int dx = game->playerX - game->enemyX;
    int dz = game->playerZ - game->enemyZ;
    int distance = abs(dx) + abs(dz);
    if (distance > 2) {
        if (game->enemyMoveTimer > 0) game->enemyMoveTimer--;
        else {
            if (abs(dx) > abs(dz)) game->enemyX += (dx > 0) ? 1 : -1;
            else if (dz) game->enemyZ += (dz > 0) ? 1 : -1;
            game->enemyMoveTimer = ENEMY_MOVE_DELAY;
        }
    }
    dx = game->playerX - game->enemyX;
    dz = game->playerZ - game->enemyZ;
    if (abs(dx) + abs(dz) <= 2) {
        if (++game->enemyAttackTimer >= 75) {
            int damage = (game->abilityActive && game->selectedRobot == 2) ? 5 : 9;
            game->playerHP -= damage;
            if (game->playerHP < 0) game->playerHP = 0;
            game->enemyAttackTimer = 0;
        }
    } else game->enemyAttackTimer = 0;
}
