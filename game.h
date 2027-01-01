#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stdint.h>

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

    int enemyX;
    int enemyZ;
    int enemyAttackTimer;

    bool abilityActive;
    int weaponSlot;
    int playerMoveTimer;
    int enemyMoveTimer;
    int weaponCooldown;
    int abilityTimer;
    int animationTick;
} GameState;

#define ROBOT_COUNT 5

extern const Robot robots[ROBOT_COUNT];

void initGame(GameState *game);
void selectRobot(GameState *game, int direction);
void startBattle(GameState *game);
void fireWeapon(GameState *game);
void updateMovement(GameState *game, uint32_t held);
void updateEnemy(GameState *game);

#endif
