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

static const Robot robots[] = {
    {"IRONCLAD", 120, 5, 25},
    {"SCORPION", 90,  9, 30},
    {"BASTION",  150, 3, 20},
    {"RAVAGER",  110, 7, 35},
    {"TITAN-X",  180, 2, 40}
};

#define ROBOT_COUNT ((int)(sizeof(robots) / sizeof(robots[0])))

static void draw_hangar(PrintConsole *top, PrintConsole *bottom, int selected, int gold)
{
    consoleSelect(top);
    printf("\x1b[1;1H\x1b[2J");
    printf("================================\n");
    printf("         MECH ARENA 3DS\n");
    printf("================================\n\n");
    printf("          ROBOT HANGAR\n\n");
    printf(" Selected Robot: %s\n\n", robots[selected].name);
    printf(" Health: %d\n", robots[selected].health);
    printf(" Speed:  %d\n", robots[selected].speed);
    printf(" Damage: %d\n\n", robots[selected].damage);
    printf(" Gold: %d\n\n", gold);
    printf(" LEFT / RIGHT - Select Robot\n");
    printf(" A - Enter Battle\n");
    printf(" START - Exit\n");

    consoleSelect(bottom);
    printf("\x1b[1;1H\x1b[2J");
    printf("HANGAR TELEMETRY\n");
    printf("----------------\n");
    printf("Chassis %d/%d ready.\n", selected + 1, ROBOT_COUNT);
}

static void draw_battle(PrintConsole *top, PrintConsole *bottom, int selected, int hp, int fired, int ability)
{
    consoleSelect(top);
    printf("\x1b[1;1H\x1b[2J");
    printf("================================\n");
    printf("          BATTLE MODE\n");
    printf("================================\n\n");
    printf(" Robot:  %s\n", robots[selected].name);
    printf(" Arena:  TEST FACILITY\n");
    printf(" Status: ACTIVE\n\n");
    printf(" Circle Pad - Move | A - Fire | X - Ability\n");
    printf(" B - Return to Hangar | START - Exit\n");

    consoleSelect(bottom);
    printf("\x1b[1;1H\x1b[2J");
    printf("COMBAT HUD\n");
    printf("----------\n");
    printf("HP: %d / %d\n", hp, robots[selected].health);
    printf("Last Action: %s\n",
           ability ? "Ability activated!" :
           fired   ? "Weapon fired!" : "Standing by");
}

int main(void)
{
    PrintConsole topConsole, bottomConsole;

    gfxInitDefault();
    consoleInit(GFX_TOP, &topConsole);
    consoleInit(GFX_BOTTOM, &bottomConsole);

    GameScreen screen = SCREEN_HANGAR;
    int selectedRobot = 0;
    int gold = 1000;
    int hp = robots[0].health;
    int fired = 0;
    int ability = 0;
    int dirty = 1;

    while (aptMainLoop())
    {
        hidScanInput();
        u32 kDown = hidKeysDown();

        if (kDown & KEY_START)
            break;

        if (screen == SCREEN_HANGAR)
        {
            if (kDown & KEY_RIGHT) {
                selectedRobot = (selectedRobot + 1) % ROBOT_COUNT;
                hp = robots[selectedRobot].health;
                dirty = 1;
            }
            if (kDown & KEY_LEFT) {
                selectedRobot = (selectedRobot + ROBOT_COUNT - 1) % ROBOT_COUNT;
                hp = robots[selectedRobot].health;
                dirty = 1;
            }
            if (kDown & KEY_A) {
                screen = SCREEN_BATTLE;
                hp = robots[selectedRobot].health;
                fired = 0;
                ability = 0;
                dirty = 1;
            }

            if (dirty) {
                draw_hangar(&topConsole, &bottomConsole, selectedRobot, gold);
                dirty = 0;
            }
        }
        else if (screen == SCREEN_BATTLE)
        {
            if (kDown & KEY_B) {
                screen = SCREEN_HANGAR;
                dirty = 1;
            }
            if (kDown & KEY_A) {
                fired = 1;
                dirty = 1;
            }
            if (kDown & KEY_X) {
                ability = 1;
                dirty = 1;
            }

            if (dirty) {
                draw_battle(&topConsole, &bottomConsole, selectedRobot, hp, fired, ability);
                dirty = 0;
            }
        }

        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    gfxExit();
    return 0;
}
