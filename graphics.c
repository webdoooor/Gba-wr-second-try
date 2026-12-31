
#include "graphics.h"
#include <math.h>
#include <string.h>

/* =========================================
   MECH ARENA 3DS
   GRAPHICS ENGINE FOUNDATION
   ========================================= */

static C3D_RenderTarget *topTarget;
static C3D_Mtx projection;

/* =========================================
   GRAPHICS INITIALIZATION
   ========================================= */

bool graphicsInit(void)
{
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
        GX_TRANSFER_FLIP_VERT(0) |
        GX_TRANSFER_OUT_TILED(0) |
        GX_TRANSFER_RAW_COPY(0) |
        GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) |
        GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) |
        GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO)
    );

    Mtx_PerspTilt(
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
   SHUTDOWN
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
    camera->y = player->y + 5.0f;
    camera->z = player->z + 9.0f;

    camera->targetX = player->x;
    camera->targetY = player->y;
    camera->targetZ = player->z;
}

/* =========================================
   ARENA
   ========================================= */

void graphicsDrawArena(const Arena3D *arena)
{
    if (!arena)
        return;

    /*
       Arena geometry will be drawn here
       using a custom Citro3D vertex buffer
       and shader.
    */
}

/* =========================================
   MECH MODEL
   ========================================= */

void graphicsDrawMech(const MechModel *mech)
{
    if (!mech)
        return;

    /*
       Mech geometry will be drawn here
       using custom 3D mesh data.

       Planned components:
       - Armored chassis
       - Mechanical legs
       - Weapon mounts
       - Armor plates
       - Moving components
    */
}

/* =========================================
   FRAME START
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
}

/* =========================================
   FRAME END
   ========================================= */

void graphicsEndFrame(void)
{
    C3D_FrameEnd(0);
}
