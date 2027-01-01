#include <3ds.h>
#include <stdio.h>
#include "game.h"

static void drawHealthBar(const char *name, int hp, int maxHP)
{
    if (hp < 0) hp = 0;
    if (hp > maxHP) hp = maxHP;

    int filled = (hp * 20) / maxHP;

    printf("%s\n[", name);

    for (int i = 0; i < 20; i++) {
        printf(i < filled ? "#" : "-");
    }

    printf("] %d/%d\n\n", hp, maxHP);
}

void uiDrawHangar(const GameState *game)
{
    consoleClear();

    printf("================================\n");
    printf("          MECH ARENA 3DS\n");
    printf("================================\n\n");

    printf("          ROBOT HANGAR\n\n");

    printf("  SELECTED: %s\n\n",
           robots[game->selectedRobot].name);

    printf("  HEALTH:  %d\n",
           robots[game->selectedRobot].health);

    printf("  DAMAGE:  %d\n",
           robots[game->selectedRobot].damage);

    printf("  SPEED:   %d\n",
           robots[game->selectedRobot].speed);

    printf("  ABILITY: %s\n\n",
           robots[game->selectedRobot].ability);

    printf("  GOLD: %d\n\n", game->gold);

    printf("--------------------------------\n");
    printf(" LEFT / RIGHT : SELECT ROBOT\n");
    printf(" A            : START BATTLE\n");
    printf(" X            : SETTINGS\n");
    printf("--------------------------------\n");
}

void uiDrawSettings(void)
{
    consoleClear();

    printf("================================\n");
    printf("           SETTINGS\n");
    printf("================================\n\n");

    printf(" MECH ARENA 3DS\n\n");
    printf(" FUTURE OPTIONS:\n\n");

    printf(" - Graphics quality\n");
    printf(" - Sound volume\n");
    printf(" - Control settings\n");
    printf(" - Camera settings\n\n");

    printf(" B : RETURN TO HANGAR\n");
}

void uiDrawBattle(const GameState *game)
{
    consoleClear();

    printf("================================\n");
    printf("           BATTLE HUD\n");
    printf("================================\n\n");

    printf(" PLAYER: %s\n\n",
           robots[game->selectedRobot].name);

    drawHealthBar("PLAYER HP", game->playerHP,
                  robots[game->selectedRobot].health);

    drawHealthBar("ENEMY HP", game->enemyHP, 150);

    printf(" WEAPON SLOT: %d\n", game->weaponSlot + 1);
    printf(" RELOAD:      %s\n", game->weaponCooldown ? "RECHARGING" : "READY");
    printf(" ABILITY:     %s\n", game->abilityActive ? "ACTIVE" : "READY");
    printf(" SHOTS FIRED: %d\n", game->shotsFired);
    printf(" KILLS:       %d\n", game->kills);
    printf(" GOLD:        %d\n\n", game->gold);

    if (game->enemyHP <= 0)
        printf(" ENEMY DEFEATED!\n");
    else if (game->playerHP <= 0)
        printf(" YOUR MECH WAS DEFEATED!\n");
    else
        printf(" BATTLE IN PROGRESS\n");

    printf("\n D-PAD : MOVE\n");
    printf(" A     : FIRE\n");
    printf(" X     : ABILITY\n");
    printf(" Y     : SWITCH WEAPON\n");
    printf(" B     : HANGAR\n");
}
