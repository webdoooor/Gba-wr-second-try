
#include "graphics.h"
#include <math.h>
#include <string.h>

/* =========================================
   MECH ARENA 3DS
   3D GRAPHICS ENGINE
   ========================================= */

static C3D_RenderTarget *topTarget;
static C3D_Mtx projection;

/* =========================================
   COLORS
   ========================================= */

#define COLOR_FLOOR  0x303840FF
#define COLOR_DARK   0x151B22FF
#define COLOR_RED    0xD83232FF
#define COLOR_BLUE   0x287BD8FF
#define COLOR_YELLOW 0xE8B832FF
#define COLOR_WHITE  0xFFFFFFFF
#define COLOR_GREEN  0x35CC75FF

/* =========================================
   GRAPHICS INITIALIZATION
   ========================================= */

bool graphicsInit(void)
{
    gfxInitDefault();

    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);

    topTarget = C3D_RenderTargetCreate(
        240,
        400,
        GPU_RB_RGBA8,
        GPU_RB_DEPTH24_STENCIL8
    );

    if (!topTarget) {
        C3D_Fini();
        return false;
    }

    C3D_RenderTargetSetOutput(
        topTarget,
        GFX_TOP,
        GFX_LEFT,
        DISPLAY_TRANSFER_FLAGS
    );

    C3D_Mtx_PerspTilt(
        &projection,
        C3D_AngleFromDegrees(55.0f),
        400.0f / 240.0f,
        0.1f,
        100.0f,
        false
    );

    return true;
}

/* =========================================
   GRAPHICS SHUTDOWN
   ========================================= */

void graphicsExit(void)
{
    if (topTarget) {
        C3D_RenderTargetDelete(topTarget);
        topTarget = NULL;
    }

    C3D_Fini();
}

/* =========================================
   CAMERA
   ========================================= */

void cameraInit(Camera3D *camera)
{
    memset(camera, 0, sizeof(Camera3D));

    camera->x = 0.0f;
    camera->y = 5.0f;
    camera->z = 9.0f;

    camera->targetY = 0.0f;
    camera->fieldOfView = 55.0f;
}

void cameraUpdate(Camera3D *camera, const MechModel *player)
{
    if (!camera || !player)
        return;

    camera->x = player->x;
    camera->z = player->z + 9.0f;

    camera->targetX = player->x;
    camera->targetY = player->y;
    camera->targetZ = player->z;
}

/* =========================================
   SIMPLE 3D BOX
   ========================================= */

static void drawBox(
    float x, float y, float z,
    float sx, float sy, float sz,
    u32 color
)
{
    C3D_Mtx model;
    Mtx_Identity(&model);

    Mtx_Translate(&model, x, y, z, true);
    Mtx_Scale(&model, sx, sy, sz);

    C3D_DrawCube(
        &model,
        color
    );
}

/* =========================================
   ARENA FLOOR
   ========================================= */

void graphicsDrawArena(const Arena3D *arena)
{
    if (!arena)
        return;

    drawBox(
        0.0f,
        -0.5f,
        0.0f,
        arena->width,
        0.5f,
        arena->depth,
        COLOR_FLOOR
    );

    /* Arena boundary structures */

    drawBox(-arena->width, 1.0f, 0,
            0.3f, 1.5f, arena->depth,
            COLOR_DARK);

    drawBox(arena->width, 1.0f, 0,
            0.3f, 1.5f, arena->depth,
            COLOR_DARK);

    drawBox(0, 1.0f, -arena->depth,
            arena->width, 1.5f, 0.3f,
            COLOR_DARK);

    drawBox(0, 1.0f, arena->depth,
            arena->width, 1.5f, 0.3f,
            COLOR_DARK);

    /* Central beacon platform */

    drawBox(
        0.0f, 0.05f, 0.0f,
        2.0f, 0.1f, 2.0f,
        COLOR_BLUE
    );
}

/* =========================================
   NON-HUMANOID MECH MODELS
   ========================================= */

void graphicsDrawMech(const MechModel *mech)
{
    if (!mech)
        return;

    float x = mech->x;
    float y = mech->y;
    float z = mech->z;

    /* Main armored chassis */

    drawBox(
        x, y + 0.9f, z,
        1.0f, 0.65f, 1.3f,
        COLOR_DARK
    );

    /* Upper armor */

    drawBox(
        x, y + 1.35f, z,
        0.8f, 0.25f, 0.9f,
        COLOR_RED
    );

    /* Side armor */

    drawBox(
        x - 0.9f, y + 0.8f, z,
        0.35f, 0.5f, 0.9f,
        COLOR_RED
    );

    drawBox(
        x + 0.9f, y + 0.8f, z,
        0.35f, 0.5f, 0.9f,
        COLOR_RED
    );

    /* Front weapon mounts */

    drawBox(
        x - 0.45f, y + 1.0f, z - 1.0f,
        0.2f, 0.2f, 0.8f,
        COLOR_YELLOW
    );

    drawBox(
        x + 0.45f, y + 1.0f, z - 1.0f,
        0.2f, 0.2f, 0.8f,
        COLOR_YELLOW
    );

    /* Four mechanical legs */

    drawBox(x - 0.8f, y + 0.2f, z - 0.8f,
            0.2f, 0.6f, 0.2f, COLOR_DARK);

    drawBox(x + 0.8f, y + 0.2f, z - 0.8f,
            0.2f, 0.6f, 0.2f, COLOR_DARK);

    drawBox(x - 0.8f, y + 0.2f, z + 0.8f,
            0.2f, 0.6f, 0.2f, COLOR_DARK);

    drawBox(x + 0.8f, y + 0.2f, z + 0.8f,
            0.2f, 0.6f, 0.2f, COLOR_DARK);
}

/* =========================================
   FRAME CONTROL
   ========================================= */

void graphicsBeginFrame(void)
{
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

    C3D_RenderTargetClear(
        topTarget,
        C3D_CLEAR_ALL,
        0x202B3AFF,
        0
    );

    C3D_FrameDrawOn(topTarget);

    C3D_Mtx projectionMatrix;
    Mtx_OrthoTilt(
        &projectionMatrix,
        -10.0f, 10.0f,
        -6.0f, 6.0f,
        0.1f, 100.0f,
        false
    );

    C3D_FVUnifMtx4x4(
        GPU_VERTEX_SHADER,
        0,
        &projectionMatrix
    );
}

void graphicsEndFrame(void)
{
    C3D_FrameEnd(0);
}
