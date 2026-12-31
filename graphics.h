
#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <3ds.h>
#include <citro3d.h>
#include <stdbool.h>

/* =========================================
   MECH ARENA 3DS - GRAPHICS HEADER
   ========================================= */

/* 3D camera */
typedef struct {
    float x;
    float y;
    float z;

    float targetX;
    float targetY;
    float targetZ;

    float fieldOfView;
} Camera3D;

/* 3D mech model */
typedef struct {
    float x;
    float y;
    float z;

    float rotation;

    float scale;

    float health;

    int modelType;
} MechModel;

/* Arena */
typedef struct {
    float width;
    float depth;
    float height;
} Arena3D;

/* Graphics initialization */
bool graphicsInit(void);

/* Graphics shutdown */
void graphicsExit(void);

/* Camera controls */
void cameraInit(Camera3D *camera);
void cameraUpdate(Camera3D *camera, const MechModel *player);

/* Arena rendering */
void graphicsDrawArena(const Arena3D *arena);

/* Robot rendering */
void graphicsDrawMech(const MechModel *mech);

/* Complete 3D frame */
void graphicsBeginFrame(void);
void graphicsEndFrame(void);

#endif
