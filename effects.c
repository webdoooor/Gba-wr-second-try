#include <3ds.h>
#include <stdbool.h>

#define MAX_PROJECTILES 32
#define MAX_EXPLOSIONS 16

typedef struct {
    float x;
    float y;
    float z;

    float targetX;
    float targetY;
    float targetZ;

    float speed;
    int life;
    bool active;
} Projectile;

typedef struct {
    float x;
    float y;
    float z;

    int life;
    float size;
    bool active;
} Explosion;

static Projectile projectiles[MAX_PROJECTILES];
static Explosion explosions[MAX_EXPLOSIONS];

static int muzzleFlash = 0;

void effectsInit(void)
{
    for (int i = 0; i < MAX_PROJECTILES; i++)
        projectiles[i].active = false;

    for (int i = 0; i < MAX_EXPLOSIONS; i++)
        explosions[i].active = false;

    muzzleFlash = 0;
}

void effectsFire(float x, float y, float z,
                 float targetX, float targetY, float targetZ)
{
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (!projectiles[i].active) {
            projectiles[i].x = x;
            projectiles[i].y = y;
            projectiles[i].z = z;

            projectiles[i].targetX = targetX;
            projectiles[i].targetY = targetY;
            projectiles[i].targetZ = targetZ;

            projectiles[i].speed = 0.25f;
            projectiles[i].life = 60;
            projectiles[i].active = true;

            muzzleFlash = 5;
            break;
        }
    }
}

void effectsExplosion(float x, float y, float z)
{
    for (int i = 0; i < MAX_EXPLOSIONS; i++) {
        if (!explosions[i].active) {
            explosions[i].x = x;
            explosions[i].y = y;
            explosions[i].z = z;

            explosions[i].life = 45;
            explosions[i].size = 0.2f;
            explosions[i].active = true;
            break;
        }
    }
}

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

        float distance = dx * dx + dy * dy + dz * dz;

        if (distance < 0.1f || p->life <= 0) {
            p->active = false;
            effectsExplosion(p->targetX,
                             p->targetY,
                             p->targetZ);
            continue;
        }

        float length = 1.0f;

        while (length * length < distance)
            length += 1.0f;

        p->x += (dx / length) * p->speed;
        p->y += (dy / length) * p->speed;
        p->z += (dz / length) * p->speed;

        p->life--;
    }

    for (int i = 0; i < MAX_EXPLOSIONS; i++) {
        Explosion *e = &explosions[i];

        if (!e->active)
            continue;

        e->life--;
        e->size += 0.025f;

        if (e->life <= 0)
            e->active = false;
    }
}

int effectsGetMuzzleFlash(void)
{
    return muzzleFlash;
}

int effectsGetActiveProjectiles(void)
{
    int count = 0;

    for (int i = 0; i < MAX_PROJECTILES; i++) {
        if (projectiles[i].active)
            count++;
    }

    return count;
}

int effectsGetActiveExplosions(void)
{
    int count = 0;

    for (int i = 0; i < MAX_EXPLOSIONS; i++) {
        if (explosions[i].active)
            count++;
    }

    return count;
}
