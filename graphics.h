
#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <3ds.h>
#include <citro3d.h>
#include <stdbool.h>

typedef struct {
    float x, y, z;
    float targetX, targetY, targetZ;
    float fieldOfView;
} Camera3D;

typedef struct {
    float x, y, z;
    float rotation;
    float scale;
    float health;
    int modelType;
    float animationPhase;
    float moveAmount;
    float recoil;
} MechModel;

typedef struct {
    float width;
    float depth;
    float height;
} Arena3D;

bool graphicsInit(void);
void graphicsExit(void);

void cameraInit(Camera3D *camera);
void cameraUpdate(Camera3D *camera, const MechModel *player);

void graphicsBeginFrame(void);
void graphicsEndFrame(void);

void graphicsDrawArena(const Arena3D *arena);
void graphicsDrawMech(const MechModel *mech);

/* Weapon effects */
void graphicsDrawProjectile(float x, float y, float z);
void graphicsDrawExplosion(float x, float y, float z, float size);

#endif
