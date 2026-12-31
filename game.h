
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stdint.h>

/* =========================================
   MECH ARENA 3DS
   GAME SYSTEM HEADER
   ========================================= */

typedef enum {
    SCREEN_HANGAR,
    SCREEN_BATTLE,
    SCREEN_SETTINGS
} GameScreen;

/* Robot information */
typedef struct {
    const char *name;

    int health;
    int speed;
    int damage;

    const char *ability;
} Robot;

/* Main game state */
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

/* Robot database */
#define ROBOT_COUNT 5

extern const Robot robots[ROBOT_COUNT];

/* Game functions */
void initGame(GameState *game);

void selectRobot(GameState *game, int direction);

void startBattle(GameState *game);

void fireWeapon(GameState *game);

void updateMovement(GameState *game, uint32_t held);

#endif
