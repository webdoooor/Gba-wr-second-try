#include <3ds.h>
#include <stdio.h>
#include <string.h>

typedef enum {
    SCREEN_HANGAR,
    SCREEN_BATTLE
} GameScreen;

typedef struct {
    const char *name;
    int health;
    int speed;
    int damage;
} Robot;

Robot robots[] = {
    {"IRONCLAD", 120, 5, 25},
    {"SCORPION", 90, 9, 30},
    {"BASTION", 150, 3, 20},
    {"RAVAGER", 110, 7, 35},
    {"TITAN-X", 180, 2, 40}
};

int main(void)
{
    gfxInitDefault();
    consoleInit(GFX_TOP, NULL);
    consoleInit(GFX_BOTTOM, NULL);

    GameScreen screen = SCREEN_HANGAR;

    int selectedRobot = 0;
    int gold = 1000;
    int battleActive = 0;

    printf("\x1b[2J");

    while (aptMainLoop())
    {
        hidScanInput();

        u32 kDown = hidKeysDown();

        if (kDown & KEY_START)
            break;

        if (screen == SCREEN_HANGAR)
        {
            if (kDown & KEY_RIGHT)
                selectedRobot =
                    (selectedRobot + 1) % 5;

            if (kDown & KEY_LEFT)
                selectedRobot =
                    (selectedRobot + 4) % 5;

            if (kDown & KEY_A)
            {
                screen = SCREEN_BATTLE;
                battleActive = 1;
            }

            printf("\x1b[2J");
            printf("================================\n");
            printf("         MECH ARENA 3DS\n");
            printf("================================\n\n");

            printf("          ROBOT HANGAR\n\n");

            printf(" Selected Robot: %s\n\n",
                   robots[selectedRobot].name);

            printf(" Health: %d\n",
                   robots[selectedRobot].health);

            printf(" Speed:  %d\n",
                   robots[selectedRobot].speed);

            printf(" Damage: %d\n\n",
                   robots[selectedRobot].damage);

            printf(" Gold: %d\n\n", gold);

            printf(" LEFT / RIGHT - Select Robot\n");
            printf(" A - Enter Battle\n");
            printf(" START - Exit\n");

            printf("\n\n");
            printf("================================\n");
        }
        else if (screen == SCREEN_BATTLE)
        {
            if (kDown & KEY_B)
            {
                screen = SCREEN_HANGAR;
                battleActive = 0;
            }

            printf("\x1b[2J");
            printf("================================\n");
            printf("          BATTLE MODE\n");
            printf("================================\n\n");

            printf(" Your Robot: %s\n\n",
                   robots[selectedRobot].name);

            printf(" Arena: TEST FACILITY\n\n");

            printf(" Battle Status: %s\n\n",
                   battleActive ? "ACTIVE" : "INACTIVE");

            printf(" Movement: Circle Pad\n");
            printf(" Fire: A\n");
            printf(" Ability: X\n\n");

            if (kDown & KEY_A)
                printf(" Weapon fired!\n");

            if (kDown & KEY_X)
                printf(" Ability activated!\n");

            printf("\n B - Return to Hangar\n");
            printf(" START - Exit\n");
        }

        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    gfxExit();
    return 0;
}
