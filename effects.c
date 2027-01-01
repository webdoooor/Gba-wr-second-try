#include <3ds.h>
#include <stdbool.h>
#include <math.h>

#define MAX_PROJECTILES 32
#define MAX_EXPLOSIONS 16

typedef struct {
    float x, y, z;
    float targetX, targetY, targetZ;
    float speed;
    int life;
    bool active;
} Projectile;

typedef struct {
    float x, y, z;
    int life;
    float size;
    bool active;
} Explosion;

static Projectile projectiles[MAX_PROJECTILES];
static Explosion explosions[MAX_EXPLOSIONS];
static int muzzleFlash = 0;

/* =========================================
   INITIALIZATION
   ========================================= */

void effectsInit(void)
{
    for (int i = 0; i < MAX_PROJECTILES; i++)
        projectiles[i].active = false;

    for (int i = 0; i < MAX_EXPLOSIONS; i++)
        explosions[i].active = false;

    muzzleFlash = 0;
}

/* =========================================
   FIRE PROJECTILE
   ========================================= */

void effectsFire(float x, float y, float z,
                 float tx, float ty, float tz)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!projectiles[i].active) {
            projectiles[i] = (Projectile){
                .x = x,
                .y = y,
                .z = z,
                .targetX = tx,
                .targetY = ty,
                .targetZ = tz,
                .speed = 0.34f,
                .life = 60,
                .active = true
            };

            muzzleFlash = 5;
            break;
        }
    }
}

/* =========================================
   CREATE EXPLOSION
   ========================================= */

void effectsExplosion(float x, float y, float z)
{
    for (int i = 0; i < MAX_EXPLOSIONS; i++) {
        if (!explosions[i].active) {
            explosions[i] = (Explosion){
                .x = x,
                .y = y,
                .z = z,
                .life = 38,
                .size = 0.16f,
                .active = true
            };

            break;
        }
    }
}

/* =========================================
   UPDATE EFFECTS
   ========================================= */

void effectsUpdate(void)
{
    if (muzzleFlash > 0)
        muzzleFlash--;

    for (int i = 0; i < MAX_PROJECTILES; i++) {
        Projectile *p = &projectiles[i];

        if (!p->active)
            continue;

        float dx = p->targetX - p->x;
        float dy = p->targetY - p->y;
        float dz = p->targetZ - p->z;

        float distance = sqrtf(
            dx * dx + dy * dy + dz * dz
        );

        if (distance <= p->speed || p->life <= 0) {
            effectsExplosion(
                p->targetX,
                p->targetY,
                p->targetZ
            );

            p->active = false;
            continue;
        }

        p->x += (dx / distance) * p->speed;
        p->y += (dy / distance) * p->speed;
        p->z += (dz / distance) * p->speed;

        p->life--;
    }

    for (int i = 0; i < MAX_EXPLOSIONS; i++) {
        Explosion *e = &explosions[i];

        if (!e->active)
            continue;

        e->life--;
        e->size += 0.032f;

        if (e->life <= 0)
            e->active = false;
    }
}

/* =========================================
   PROJECTILE ACCESS
   ========================================= */

int effectsGetProjectileCount(void)
{
    int count = 0;

    for (int i = 0; i < MAX_PROJECTILES; i++)
        if (projectiles[i].active)
            count++;

    return count;
}

bool effectsGetProjectile(int index,
                          float *x, float *y, float *z)
{
    if (index < 0 || index >= MAX_PROJECTILES)
        return false;

    if (!projectiles[index].active)
        return false;

    *x = projectiles[index].x;
    *y = projectiles[index].y;
    *z = projectiles[index].z;

    return true;
}

/* =========================================
   EXPLOSION ACCESS
   ========================================= */

int effectsGetExplosionCount(void)
{
    int count = 0;

    for (int i = 0; i < MAX_EXPLOSIONS; i++)
        if (explosions[i].active)
            count++;

    return count;
}

bool effectsGetExplosion(int index,
                         float *x, float *y, float *z,
                         float *size)
{
    if (index < 0 || index >= MAX_EXPLOSIONS)
        return false;

    if (!explosions[index].active)
        return false;

    *x = explosions[index].x;
    *y = explosions[index].y;
    *z = explosions[index].z;
    *size = explosions[index].size;

    return true;
}

/* =========================================
   MUZZLE FLASH
   ========================================= */

int effectsGetMuzzleFlash(void)
{
    return muzzleFlash;
}
