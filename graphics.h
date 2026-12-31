#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <3ds.h>
#include <citro3d.h>
#include <stdbool.h>

/* =========================================
   MECH ARENA 3DS
   GRAPHICS HEADER
   ========================================= */

typedef struct {
    float x;
    float y;
    float z;

    float targetX;
    float targetY;
    float targetZ;

    float fieldOfView;
} Camera3D;

typedef struct {
    float x;
    float y;
    float z;

    float rotation;
    float scale;
    float health;

    int modelType;
} MechModel;

typedef struct {
    float width;
    float depth;
    float height;
} Arena3D;

/* Graphics lifecycle */
bool graphicsInit(void);
void graphicsExit(void);

/* Camera */
void cameraInit(Camera3D *camera);
void cameraUpdate(Camera3D *camera,
                  const MechModel *player);

/* Rendering */
void graphicsBeginFrame(void);
void graphicsEndFrame(void);

void graphicsDrawArena(const Arena3D *arena);
void graphicsDrawMech(const MechModel *mech);

#endif
