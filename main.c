/*
 * MECH ARENA GBA - standalone direct-register homebrew
 * Video: Mode 3 bitmap, 240x160, 15-bit BGR color.
 * Input: KEYINPUT. Save: SRAM byte writes at 0x0E000000.
 * Controls: D-pad move/select, A fire/confirm, B ability/back,
 * L/R change hangar tabs, L+R orbital support, START launch/pause.
 */
#include <stdint.h>

#define REG_DISPCNT (*(volatile uint16_t *)0x04000000u)
#define REG_VCOUNT (*(volatile uint16_t *)0x04000006u)
#define REG_KEYINPUT (*(volatile uint16_t *)0x04000130u)
#define REG_SOUNDCNT_X (*(volatile uint16_t *)0x04000084u)
#define REG_SOUNDCNT_L (*(volatile uint16_t *)0x04000080u)
#define REG_SOUND1CNT_L (*(volatile uint16_t *)0x04000060u)
#define REG_SOUND1CNT_H (*(volatile uint16_t *)0x04000062u)
#define REG_SOUND1CNT_X (*(volatile uint16_t *)0x04000064u)
#define VRAM ((volatile uint16_t *)0x06000000u)
#define SRAM ((volatile uint8_t *)0x0E000000u)
#define KEY_A 1u
#define KEY_B 2u
#define KEY_SELECT 4u
#define KEY_START 8u
#define KEY_RIGHT 16u
#define KEY_LEFT 32u
#define KEY_UP 64u
#define KEY_DOWN 128u
#define KEY_R 256u
#define KEY_L 512u
#define RGB(r,g,b) ((uint16_t)(((r)&31u)|(((g)&31u)<<5)|(((b)&31u)<<10)))
#define W 240
#define H 160

typedef struct {
    const char *name;
    uint16_t color;
    uint16_t hp;
    uint8_t speed, slots, shape, ability;
} Mech;

static const Mech roster[15] = {
    {"SPARROW", RGB(8,24,29), 80,5,2,0,0},
    {"VANGUARD",RGB(10,19,28),120,4,2,1,1},
    {"BASTION", RGB(20,22,25),190,2,3,2,2},
    {"STRIDER", RGB(22,25,8),95,5,2,3,0},
    {"RAVAGER", RGB(27,12,8),145,3,3,4,3},
    {"FALCON", RGB(8,24,27),110,4,3,5,4},
    {"TITAN", RGB(22,16,10),220,2,4,2,2},
    {"WRAITH", RGB(19,10,25),130,4,2,0,5},
    {"COLOSSUS",RGB(18,20,24),250,1,4,2,6},
    {"NIGHTHAWK",RGB(5,18,20),105,5,2,5,5},
    {"DEMOLISHER",RGB(28,10,5),175,2,4,2,6},
    {"PHANTOM",RGB(14,14,28),135,4,3,3,5},
    {"TITAN-01",RGB(25,12,7),280,2,5,2,7},
    {"ABYSS",RGB(10,8,25),240,4,4,3,8},
    {"APEX",RGB(8,25,29),210,5,5,5,9}
};
static const char *ability_names[10] = {
    "BOOST DASH","KINETIC DASH","AEGIS WALL","OVERDRIVE","HOVER BURST",
    "STEALTH FIELD","SIEGE MODE","CORE MELTDOWN","VOID NOVA","ORBITAL DOMINION"
};
static const char *weapon_names[6] = {"PUNISHER","ROCKET","ENERGY","SHOTGUN","SNIPER","ARTILLERY"};
static const uint8_t font[36][5] = {
 {126,17,17,17,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
 {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
 {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
 {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
 {62,65,81,33,94},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},
 {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
 {7,8,112,8,7},{97,81,73,69,67},
 {62,69,73,81,62},{0,66,127,64,0},{98,81,73,73,70},{34,73,73,73,54},
 {24,20,18,127,16},{47,73,73,73,49},{62,73,73,73,50},{1,113,9,5,3},
 {54,73,73,73,54},{38,73,73,73,62}
};

enum { SCR_TUTORIAL, SCR_HANGAR, SCR_BATTLE, SCR_MARKET, SCR_PADS, SCR_PAUSE, SCR_RESULT };
static uint16_t keys, previous, pressed;
static uint32_t frame_no;
static uint8_t screen = SCR_TUTORIAL, tutorial_step, selected, deck_pos, arena, weapon;
static uint8_t unlocked[15] = {1,1,1,1,1,0,0,0,0,0,0,0,0,0,0};
static uint8_t deck[5] = {0,1,2,3,4};
static uint8_t modules[6], weapon_owned[6] = {1,1,0,0,0,0};
static uint16_t credits = 250, gold = 40, bronze_keys = 1, silver_keys, gold_keys;
static uint16_t common_pads = 1, rare_pads, elite_pads, wins, kills_total;
static int px = 120, py = 112, enemy_x = 180, enemy_y = 65;
static int player_hp = 100, enemy_hp = 70, orbital_charge, dash_timer, invuln_timer;
static int shot_timer, enemy_timer, match_ticks, beacon_owner, beacon_progress;
static int target_hp = 45, tutorial_dummy_hp = 80, result_reward;
static int message_timer;
static int shot_flash;
static char save_dirty;

static void wait_vblank(void) {
    while (REG_VCOUNT >= 160u) { }
    while (REG_VCOUNT < 160u) { }
}
static void pixel(int x, int y, uint16_t c) {
    if (x >= 0 && x < W && y >= 0 && y < H) VRAM[y * W + x] = c;
}
static void rect(int x, int y, int w, int h, uint16_t c) {
    int xx, yy;
    for (yy = 0; yy < h; ++yy)
        for (xx = 0; xx < w; ++xx) pixel(x + xx, y + yy, c);
}
static void line(int x0, int y0, int x1, int y1, uint16_t c) {
    int dx = x1 > x0 ? x1-x0 : x0-x1;
    int sx = x0 < x1 ? 1 : -1;
    int dy = -(y1 > y0 ? y1-y0 : y0-y1);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        int e2;
        pixel(x0,y0,c);
        if (x0 == x1 && y0 == y1) break;
        e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}
static void clear(uint16_t c) {
    int i;
    for (i = 0; i < W*H; ++i) VRAM[i] = c;
}
static void draw_text(int x, int y, const char *s, uint16_t c) {
    while (*s != '\0') {
        char ch = *s++;
        int n = -1, col, row;
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
        if (ch >= 'A' && ch <= 'Z') n = ch - 'A';
        else if (ch >= '0' && ch <= '9') n = 26 + ch - '0';
        if (n >= 0) {
            for (col=0; col<5; ++col)
                for (row=0; row<7; ++row)
                    if ((font[n][col] & (1u << row)) != 0u) pixel(x+col,y+row,c);
        }
        x += 6;
        if (x > 234) break;
    }
}
static void center_text(int y, const char *s, uint16_t c) {
    int len = 0;
    const char *p = s;
    while (*p++ != '\0') ++len;
    draw_text((W-len*6)/2,y,s,c);
}
static void sound(uint16_t freq, uint8_t length) {
    REG_SOUNDCNT_X = 0x0080;
    REG_SOUNDCNT_L = 0x1177;
    REG_SOUND1CNT_L = 0xF780;
    REG_SOUND1CNT_H = (uint16_t)(0x8000u | ((uint16_t)(length & 7u) << 8) | 0x0040u);
    REG_SOUND1CNT_X = (uint16_t)(0x8000u | (2048u - (uint32_t)freq));
}
static void header(const char *s) {
    rect(0,0,W,16,RGB(2,6,13));
    draw_text(5,5,s,RGB(21,29,31));
}
static void draw_health(int x, int y, int value, int max, uint16_t color) {
    int width = (value * 70) / max;
    rect(x,y,72,5,RGB(12,12,16));
    rect(x+1,y+1,width,3,color);
}
static void draw_mech(int x, int y, uint16_t color, uint8_t shape, int scale) {
    uint16_t dark = RGB(4,7,12), light = RGB(24,27,29), glow = RGB(31,27,8);
    int s = scale;
    if (shape == 0) { /* compact spider scout */
        rect(x-5*s,y-5*s,10*s,10*s,color);
        rect(x-9*s,y-3*s,4*s,3*s,color); rect(x+5*s,y-3*s,4*s,3*s,color);
        line(x-6*s,y+2*s,x-11*s,y+7*s,color); line(x+6*s,y+2*s,x+11*s,y+7*s,color);
        line(x-4*s,y-3*s,x-9*s,y-8*s,color); line(x+4*s,y-3*s,x+9*s,y-8*s,color);
    } else if (shape == 1) { /* broad shield brawler */
        rect(x-8*s,y-6*s,16*s,12*s,color); rect(x-12*s,y-4*s,4*s,9*s,light);
        rect(x+8*s,y-4*s,4*s,9*s,color); rect(x-4*s,y-9*s,8*s,3*s,light);
        rect(x-6*s,y+6*s,4*s,4*s,dark); rect(x+2*s,y+6*s,4*s,4*s,dark);
    } else if (shape == 2) { /* quadruped heavy */
        rect(x-7*s,y-6*s,14*s,12*s,color); rect(x-12*s,y-7*s,5*s,5*s,light);
        rect(x+7*s,y-7*s,5*s,5*s,light); rect(x-11*s,y+4*s,5*s,5*s,color);
        rect(x+6*s,y+4*s,5*s,5*s,color); rect(x-3*s,y-10*s,6*s,4*s,glow);
    } else if (shape == 3) { /* low six-legged crawler */
        rect(x-8*s,y-4*s,16*s,8*s,color);
        line(x-6*s,y+2*s,x-12*s,y+8*s,color); line(x-2*s,y+3*s,x-5*s,y+10*s,color);
        line(x+2*s,y+3*s,x+5*s,y+10*s,color); line(x+6*s,y+2*s,x+12*s,y+8*s,color);
        rect(x-3*s,y-7*s,6*s,3*s,glow);
    } else if (shape == 4) { /* twin cannon tracked chassis */
        rect(x-8*s,y-6*s,16*s,12*s,color); rect(x-12*s,y-7*s,4*s,14*s,dark);
        rect(x+8*s,y-7*s,4*s,14*s,dark); rect(x-10*s,y-9*s,6*s,3*s,light);
        rect(x+4*s,y-9*s,6*s,3*s,light);
    } else { /* hover platform */
        rect(x-9*s,y-5*s,18*s,10*s,color); rect(x-5*s,y-9*s,10*s,4*s,light);
        rect(x-6*s,y+6*s,12*s,2*s,glow); rect(x-12*s,y-2*s,3*s,4*s,light);
        rect(x+9*s,y-2*s,3*s,4*s,light);
    }
    rect(x-2*s,y-2*s,4*s,3*s,glow);
}
static void save_game(void) {
    uint8_t i;
    SRAM[0] = 'M'; SRAM[1] = 'A'; SRAM[2] = 2;
    SRAM[3] = (uint8_t)credits; SRAM[4] = (uint8_t)(credits >> 8);
    SRAM[5] = (uint8_t)gold; SRAM[6] = (uint8_t)(gold >> 8);
    SRAM[7] = (uint8_t)bronze_keys; SRAM[8] = (uint8_t)silver_keys; SRAM[9] = (uint8_t)gold_keys;
    SRAM[10] = (uint8_t)common_pads; SRAM[11] = (uint8_t)rare_pads; SRAM[12] = (uint8_t)elite_pads;
    SRAM[13] = (uint8_t)wins; SRAM[14] = (uint8_t)kills_total;
    for (i=0;i<15;++i) SRAM[16+i] = unlocked[i];
    for (i=0;i<5;++i) SRAM[32+i] = deck[i];
    for (i=0;i<6;++i) SRAM[40+i] = weapon_owned[i];
    save_dirty = 0;
}
static void load_game(void) {
    uint8_t i;
    if (SRAM[0] != 'M' || SRAM[1] != 'A' || SRAM[2] != 2) return;
    credits = (uint16_t)(SRAM[3] | ((uint16_t)SRAM[4] << 8));
    gold = (uint16_t)(SRAM[5] | ((uint16_t)SRAM[6] << 8));
    bronze_keys=SRAM[7]; silver_keys=SRAM[8]; gold_keys=SRAM[9];
    common_pads=SRAM[10]; rare_pads=SRAM[11]; elite_pads=SRAM[12];
    wins=SRAM[13]; kills_total=SRAM[14];
    for (i=0;i<15;++i) unlocked[i] = SRAM[16+i] ? 1u : 0u;
    for (i=0;i<5;++i) if (SRAM[32+i] < 15u) deck[i]=SRAM[32+i];
    for (i=0;i<6;++i) weapon_owned[i] = SRAM[40+i] ? 1u : 0u;
}
static void mark_save(void) { save_dirty = 1; }

static void draw_hangar(void) {
    int i;
    clear(RGB(3,8,15)); header("MECH ARENA  /  HANGAR");
    center_text(22,"SELECT YOUR MACHINE",RGB(25,30,31));
    draw_mech(120,60,roster[selected].color,roster[selected].shape,2);
    draw_text(8,83,roster[selected].name,RGB(31,29,14));
    draw_text(8,96,"HP",RGB(17,25,31)); draw_health(28,97,roster[selected].hp,280,RGB(5,25,13));
    draw_text(8,107,"SPD",RGB(17,25,31)); draw_text(38,107,roster[selected].speed==5?"5 FAST":roster[selected].speed==4?"4 QUICK":roster[selected].speed==3?"3 MID":roster[selected].speed==2?"2 SLOW":"1 HEAVY",RGB(24,28,30));
    draw_text(8,118,"SLOTS",RGB(17,25,31)); draw_text(48,118,roster[selected].slots==5?"5":roster[selected].slots==4?"4":roster[selected].slots==3?"3":"2",RGB(24,28,30));
    draw_text(8,129,"ABILITY",RGB(17,25,31)); draw_text(55,129,ability_names[roster[selected].ability],RGB(25,22,12));
    draw_text(8,145,"A EQUIP  START BATTLE  B TUTORIAL  L MARKET  R PADS",RGB(19,25,29));
    draw_text(8,18,"DECK",RGB(12,22,31));
    for (i=0;i<5;++i) {
        rect(8+i*45,28,39,12,roster[deck[i]].color);
        if ((int)i == deck_pos) rect(8+i*45,27,39,1,RGB(31,28,8));
    }
    draw_text(180,18,"CREDITS",RGB(18,25,29));
}
static void draw_tutorial(void) {
    int i;
    clear(RGB(4,10,17)); header("TRAINING SIMULATION");
    for (i=0;i<6;++i) line(8+i*44,22,8+i*44,139,RGB(7,18,24));
    for (i=0;i<5;++i) line(8,22+i*24,232,22+i*24,RGB(7,18,24));
    rect(184,39,20,20,RGB(2,23,8)); rect(190,45,8,8,RGB(8,31,12));
    draw_mech(px,py,roster[0].color,roster[0].shape,1);
    draw_mech(48,55,RGB(26,8,5),2,1);
    draw_mech(190,96,RGB(24,8,5),2,1);
    if (tutorial_step==0) center_text(144,"D PAD MOVE TO GREEN BEACON",RGB(15,31,15));
    else if (tutorial_step==1) center_text(144,"PRESS A TO DESTROY TARGET DRONE",RGB(31,24,10));
    else if (tutorial_step==2) center_text(144,"PRESS B TO DODGE INCOMING FIRE",RGB(31,24,10));
    else if (tutorial_step==3) center_text(144,"HOLD L AND R FOR ORBITAL STRIKE",RGB(31,24,10));
    else center_text(144,"TRAINING COMPLETE PRESS START",RGB(15,31,15));
}
static void draw_battle(void) {
    int i;
    clear(RGB(5,10,16)); header(arena==0?"ARENA 01 / SCRAP YARD":arena==1?"ARENA 02 / FROST GRID":"ARENA 03 / NIGHT DOCK");
    for (i=0;i<240;i+=16) line(i,18,i,159,RGB(7,14,20));
    for (i=18;i<160;i+=16) line(0,i,239,i,RGB(7,14,20));
    rect(100,55,40,40,RGB(3,18,9)); rect(108,63,24,24,RGB(5,25,12));
    draw_mech(px,py,roster[deck[0]].color,roster[deck[0]].shape,1);
    draw_mech(enemy_x,enemy_y,RGB(25,7,5),2,1);
    if (shot_flash > 0) line(px,py-5,enemy_x,enemy_y,RGB(31,25,8));
    draw_health(8,22,player_hp,roster[deck[0]].hp,RGB(5,27,12));
    draw_health(160,22,enemy_hp,120,RGB(28,6,5));
    rect(8,31,orbital_charge*70/100,3,RGB(5,17,31));
    draw_text(8,143,"A FIRE B SKILL SELECT WEAPON L+R ORBIT",RGB(24,27,30));
    draw_text(160,31,beacon_owner==1?"BEACON HELD":"CAPTURE ZONE",RGB(20,26,21));
}
static void draw_market(void) {
    clear(RGB(7,5,13)); header("BLACK MARKET / SUPPLY CRATES");
    draw_text(12,37,"A BRONZE KEY",RGB(25,20,12)); draw_text(12,49,"B SILVER KEY",RGB(20,25,31));
    draw_text(12,61,"R GOLD KEY",RGB(31,25,8));
    draw_text(12,88,"BRONZE",RGB(24,19,10)); draw_text(90,88,"SILVER",RGB(20,24,31)); draw_text(170,88,"GOLD",RGB(31,25,8));
    draw_text(12,103,"COMMON LOOT",RGB(20,25,20)); draw_text(90,103,"RARE LOOT",RGB(20,22,31)); draw_text(170,103,"BOSS BLUEPRINT",RGB(31,24,12));
    draw_text(12,133,"START RETURN",RGB(22,27,30));
}
static void draw_pads(void) {
    clear(RGB(5,8,15)); header("DATA PAD DECRYPTION");
    center_text(29,"CHOOSE A DATA PAD",RGB(24,28,31));
    draw_text(15,54,"A COMMON PAD",RGB(20,25,20)); draw_text(15,75,"B RARE PAD",RGB(20,22,31));
    draw_text(15,96,"R ELITE PAD",RGB(31,24,12)); draw_text(15,126,"BLUEPRINTS AND PILOT MODULES",RGB(18,25,29));
    draw_text(15,140,"START RETURN",RGB(22,27,30));
}
static void start_battle(void) {
    screen=SCR_BATTLE; px=120; py=116; player_hp=roster[deck[0]].hp; arena=(uint8_t)(wins%3u);
    enemy_x=190; enemy_y=68; enemy_hp=120; orbital_charge=0;
    dash_timer=0; invuln_timer=0; shot_timer=0; enemy_timer=35;
    match_ticks=0; beacon_owner=0; beacon_progress=0; result_reward=0;
}
static void finish_battle(uint8_t won) {
    screen=SCR_RESULT;
    if (won) {
        ++wins; credits=(uint16_t)(credits+120u); gold=(uint16_t)(gold+5u);
        ++common_pads; if ((wins%3u)==0u) ++rare_pads;
        if ((wins%5u)==0u) ++silver_keys;
        result_reward=1;
    } else {
        credits=(uint16_t)(credits+30u); ++common_pads; result_reward=0;
    }
    mark_save(); save_game();
}
static void tutorial_update(void) {
    if (tutorial_step==0u) {
        if (keys&KEY_LEFT) --px;
        if (keys&KEY_RIGHT) ++px;
        if (keys&KEY_UP) --py;
        if (keys&KEY_DOWN) ++py;
        if (px>174 && py<70) { tutorial_step=1; sound(950,2); }
    } else if (tutorial_step==1u) {
        if (pressed&KEY_A) { target_hp-=15; sound(1250,1); if (target_hp<=0) tutorial_step=2; }
    } else if (tutorial_step==2u) {
        if (pressed&KEY_B) { tutorial_step=3; sound(1600,1); }
    } else if (tutorial_step==3u) {
        if ((keys&(KEY_L|KEY_R))==(KEY_L|KEY_R)) {
            tutorial_step=4; ++bronze_keys; ++common_pads; mark_save(); sound(1900,3);
        }
    } else if (pressed&KEY_START) {
        screen=SCR_HANGAR; selected=0; save_game();
    }
    if (px<12) px=12;
    if (px>228) px=228;
    if (py<28) py=28;
    if (py>135) py=135;
}
static void battle_update(void) {
    int speed=roster[deck[0]].speed;
    ++match_ticks;
    if (shot_flash>0) --shot_flash;
    if (keys&KEY_LEFT) px-=speed;
    if (keys&KEY_RIGHT) px+=speed;
    if (keys&KEY_UP) py-=speed;
    if (keys&KEY_DOWN) py+=speed;
    if (px<8) px=8;
    if (px>232) px=232;
    if (py<26) py=26;
    if (py>137) py=137;
    if (dash_timer>0) --dash_timer;
    if (invuln_timer>0) --invuln_timer;
    if (shot_timer>0) --shot_timer;
    if (enemy_timer>0) --enemy_timer;
    if ((pressed&KEY_B) && dash_timer==0) {
        uint8_t ability=roster[deck[0]].ability;
        dash_timer=40;
        if (ability==2u || ability==5u) invuln_timer=55;
        else if (ability==8u) { enemy_hp-=35; invuln_timer=18; }
        else if (ability==9u) { orbital_charge=100; invuln_timer=18; }
        else if (ability==3u || ability==7u) { orbital_charge+=35; invuln_timer=25; }
        else invuln_timer=22;
        if (ability!=2u && ability!=5u && ability!=8u && ability!=9u && ability!=3u && ability!=7u) {
            if (keys&KEY_LEFT) px-=24; else if (keys&KEY_RIGHT) px+=24;
            else if (keys&KEY_UP) py-=24; else py+=24;
        }
        sound(1500,1);
    }
    if ((pressed&KEY_A) && shot_timer==0) {
        shot_timer=10; shot_flash=4; sound(1100,1);
        if (enemy_hp>0) {
            enemy_hp-= (weapon==4u)?24:14;
            orbital_charge+= (weapon==1u)?18:12;
            if (enemy_hp<=0) {
                ++kills_total; credits=(uint16_t)(credits+25u);
                enemy_hp=120; enemy_x=24+(int)(frame_no%185u); enemy_y=40+(int)(frame_no%75u);
            }
        }
    }
    if ((keys&(KEY_L|KEY_R))==(KEY_L|KEY_R) && orbital_charge>=100) {
        orbital_charge=0; enemy_hp-=55; sound(500,5);
        if (enemy_hp<=0) { ++kills_total; credits=(uint16_t)(credits+40u); enemy_hp=120; }
    }
    if ((match_ticks%12)==0) {
        if (enemy_x<px) ++enemy_x; else if (enemy_x>px) --enemy_x;
        if (enemy_y<py) ++enemy_y; else if (enemy_y>py) --enemy_y;
    }
    if (enemy_timer==0) {
        enemy_timer=35;
        if (invuln_timer==0 && (px-enemy_x)*(px-enemy_x)+(py-enemy_y)*(py-enemy_y)<15000) player_hp-=8;
    }
    if (px>100 && px<140 && py>55 && py<95) {
        if (beacon_progress<100) ++beacon_progress;
        if (beacon_progress>=100) beacon_owner=1;
    } else if (beacon_progress>0 && beacon_owner==0) --beacon_progress;
    if (match_ticks>1800 || (beacon_owner==1 && match_ticks>900)) finish_battle(1);
    if (player_hp<=0) finish_battle(0);
}
static void crate_open(uint8_t tier) {
    if (tier==0u && bronze_keys>0u) {
        --bronze_keys; credits=(uint16_t)(credits+75u);
        if ((frame_no%3u)==0u) unlocked[5]=1; else weapon_owned[2]=1;
    } else if (tier==1u && silver_keys>0u) {
        --silver_keys; credits=(uint16_t)(credits+160u); unlocked[6]=1; weapon_owned[3]=1;
    } else if (tier==2u && gold_keys>0u) {
        --gold_keys; credits=(uint16_t)(credits+350u); unlocked[12]=1; modules[0]=1;
    } else return;
    mark_save(); sound(1800,3);
}
static void pad_open(uint8_t tier) {
    uint8_t pick;
    if (tier==0u && common_pads>0u) {
        --common_pads; pick=(uint8_t)(5u+(frame_no%6u)); unlocked[pick]=1;
    } else if (tier==1u && rare_pads>0u) {
        --rare_pads; pick=(uint8_t)(8u+(frame_no%4u)); unlocked[pick]=1; modules[1]=1;
    } else if (tier==2u && elite_pads>0u) {
        --elite_pads; pick=(uint8_t)(12u+(frame_no%3u)); unlocked[pick]=1; modules[2]=1;
    } else return;
    mark_save(); sound(1600,2);
}
int main(void) {
    REG_DISPCNT=0x0403u;
    load_game();
    for (;;) {
        wait_vblank();
        previous=keys; keys=(uint16_t)(~REG_KEYINPUT)&0x03ffu; pressed=(uint16_t)(keys&~previous);
        ++frame_no;
        if (message_timer>0) --message_timer;
        if (screen==SCR_TUTORIAL) { tutorial_update(); draw_tutorial(); }
        else if (screen==SCR_HANGAR) {
            if (pressed&KEY_LEFT) selected=(uint8_t)((selected+14u)%15u);
            if (pressed&KEY_RIGHT) selected=(uint8_t)((selected+1u)%15u);
            if (!unlocked[selected]) selected=0;
            if (pressed&KEY_A) { deck[deck_pos]=selected; deck_pos=(uint8_t)((deck_pos+1u)%5u); mark_save(); sound(900,1); }
            if (pressed&KEY_UP) deck_pos=(uint8_t)((deck_pos+4u)%5u);
            if (pressed&KEY_DOWN) deck_pos=(uint8_t)((deck_pos+1u)%5u);
            if (pressed&KEY_SELECT) {
                uint8_t tries;
                for (tries=0; tries<6u; ++tries) {
                    weapon=(uint8_t)((weapon+1u)%6u);
                    if (weapon_owned[weapon]) break;
                }
            }
            if (pressed&KEY_START) start_battle();
            if (pressed&KEY_B) { tutorial_step=0; px=20; py=112; target_hp=45; screen=SCR_TUTORIAL; }
            if (pressed&KEY_L) screen=SCR_MARKET;
            if (pressed&KEY_R) screen=SCR_PADS;
            draw_hangar();
        } else if (screen==SCR_BATTLE) {
            battle_update();
            if (pressed&KEY_SELECT) {
                uint8_t tries;
                for (tries=0; tries<6u; ++tries) {
                    weapon=(uint8_t)((weapon+1u)%6u);
                    if (weapon_owned[weapon]) break;
                }
            }
            if (pressed&KEY_START) screen=SCR_PAUSE;
            draw_battle();
        } else if (screen==SCR_MARKET) {
            if (pressed&KEY_A) crate_open(0);
            if (pressed&KEY_B) crate_open(1);
            if (pressed&KEY_R) crate_open(2);
            if (pressed&KEY_START) { screen=SCR_HANGAR; save_game(); }
            draw_market();
        } else if (screen==SCR_PADS) {
            if (pressed&KEY_A) pad_open(0);
            if (pressed&KEY_B) pad_open(1);
            if (pressed&KEY_R) pad_open(2);
            if (pressed&KEY_START) { screen=SCR_HANGAR; save_game(); }
            draw_pads();
        } else if (screen==SCR_PAUSE) {
            clear(RGB(3,7,14)); header("BATTLE PAUSED"); center_text(55,"START RESUME",RGB(25,30,31));
            center_text(75,"SELECT HANGAR",RGB(25,30,31));
            if (pressed&KEY_START) screen=SCR_BATTLE;
            if (pressed&KEY_SELECT) { screen=SCR_HANGAR; save_game(); }
        } else if (screen==SCR_RESULT) {
            clear(RGB(3,8,15)); header("MATCH REPORT");
            center_text(42,result_reward?"VICTORY":"DEFEAT",result_reward?RGB(15,31,15):RGB(31,12,8));
            center_text(65,"CREDITS AND DATA PAD AWARDED",RGB(23,27,30));
            center_text(91,"PRESS START FOR HANGAR",RGB(25,30,31));
            if (pressed&KEY_START) { screen=SCR_HANGAR; save_game(); }
        }
        if (save_dirty && (frame_no%120u)==0u) save_game();
    }
    return 0;
}
