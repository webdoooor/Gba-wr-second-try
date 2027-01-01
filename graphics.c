#include "graphics.h"
#include <math.h>
#include <string.h>

extern const unsigned char _binary_vshader_shbin_start[];
extern const unsigned char _binary_vshader_shbin_end[];

#define MAX_VERTICES 3600
#define PI 3.14159265358979323846f

typedef struct {
    float x, y, z;
    float r, g, b;
} Vertex;

static C3D_RenderTarget *topTarget = NULL;
static DVLB_s *shaderDvlb = NULL;
static shaderProgram_s shaderProgram;

static bool citro3dReady = false;

static Vertex *arenaVertices = NULL;
static Vertex *mechVertices = NULL;
static Vertex *activeVertices = NULL;

static int vertexCount = 0;

static int projectionLocation;
static int modelViewLocation;

static C3D_Mtx projection;
static C3D_Mtx viewMatrix;
static C3D_Mtx modelMatrix;
static C3D_Mtx combinedMatrix;

static Camera3D activeCamera;

/* =========================================
   VERTEX SYSTEM
   ========================================= */

static void addVertex(
    float x, float y, float z,
    float r, float g, float b)
{
    if (!activeVertices || vertexCount >= MAX_VERTICES)
        return;

    activeVertices[vertexCount++] = (Vertex){
        x, y, z, r, g, b
    };
}

static void addTriangle(Vertex a, Vertex b, Vertex c)
{
    addVertex(a.x, a.y, a.z, a.r, a.g, a.b);
    addVertex(b.x, b.y, b.z, b.r, b.g, b.b);
    addVertex(c.x, c.y, c.z, c.r, c.g, c.b);
}

static void addBoxRot(
    float x, float y, float z,
    float sx, float sy, float sz,
    float angle,
    float r, float g, float b)
{
    float c = cosf(angle);
    float s = sinf(angle);

    Vertex p[8];

    float px[8] = {
        -sx, sx, sx, -sx,
        -sx, sx, sx, -sx
    };

    float py[8] = {
        -sy, -sy, sy, sy,
        -sy, -sy, sy, sy
    };

    float pz[8] = {
        -sz, -sz, -sz, -sz,
        sz, sz, sz, sz
    };

    for (int i = 0; i < 8; i++) {
        p[i].x = x + px[i] * c + pz[i] * s;
        p[i].y = y + py[i];
        p[i].z = z - px[i] * s + pz[i] * c;

        p[i].r = r;
        p[i].g = g;
        p[i].b = b;
    }

    int faces[12][3] = {
        {0,1,2}, {0,2,3},
        {4,6,5}, {4,7,6},
        {0,4,5}, {0,5,1},
        {3,2,6}, {3,6,7},
        {0,3,7}, {0,7,4},
        {1,5,6}, {1,6,2}
    };

    for (int i = 0; i < 12; i++) {
        addTriangle(
            p[faces[i][0]],
            p[faces[i][1]],
            p[faces[i][2]]
        );
    }
}

static void addBox(
    float x, float y, float z,
    float sx, float sy, float sz,
    float r, float g, float b)
{
    addBoxRot(
        x, y, z,
        sx, sy, sz,
        0.0f,
        r, g, b
    );
}

static void addBeam(
    float x1, float y1, float z1,
    float x2, float y2, float z2,
    float width,
    float r, float g, float b)
{
    float dx = x2 - x1;
    float dz = z2 - z1;

    float length = sqrtf(dx * dx + dz * dz);
    float angle = atan2f(dx, dz);

    addBoxRot(
        (x1 + x2) * 0.5f,
        (y1 + y2) * 0.5f,
        (z1 + z2) * 0.5f,
        width,
        fabsf(y2 - y1) * 0.5f + width,
        length * 0.5f + width,
        angle,
        r, g, b
    );
}

/* =========================================
   MATERIAL COLORS
   ========================================= */

#define METAL_R 0.22f
#define METAL_G 0.25f
#define METAL_B 0.30f

#define DARK_R 0.08f
#define DARK_G 0.10f
#define DARK_B 0.13f

#define LIGHT_R 0.65f
#define LIGHT_G 0.70f
#define LIGHT_B 0.76f

/* =========================================
   UPGRADED BATTLE ARENA
   ========================================= */

static void buildArena(const Arena3D *arena)
{
    activeVertices = arenaVertices;
    vertexCount = 0;

    float w = arena->width * 0.5f;
    float d = arena->depth * 0.5f;

    /* Main metallic floor */

    addBox(
        0.0f, -0.25f, 0.0f,
        w, 0.25f, d,
        0.17f, 0.20f, 0.25f
    );

    /* Floor grid - X direction */

    for (int i = -8; i <= 8; i++) {
        addBox(
            (float)i, 0.015f, 0.0f,
            0.025f, 0.012f, d - 0.5f,
            0.25f, 0.31f, 0.37f
        );
    }

    /* Floor grid - Z direction */

    for (int i = -8; i <= 8; i++) {
        addBox(
            0.0f, 0.016f, (float)i,
            w - 0.5f, 0.012f, 0.025f,
            0.25f, 0.31f, 0.37f
        );
    }

    /* Arena perimeter walls */

    addBox(
        0.0f, 0.65f, -d,
        w, 0.65f, 0.25f,
        0.24f, 0.29f, 0.35f
    );

    addBox(
        0.0f, 0.65f, d,
        w, 0.65f, 0.25f,
        0.24f, 0.29f, 0.35f
    );

    addBox(
        -w, 0.65f, 0.0f,
        0.25f, 0.65f, d,
        0.24f, 0.29f, 0.35f
    );

    addBox(
        w, 0.65f, 0.0f,
        0.25f, 0.65f, d,
        0.24f, 0.29f, 0.35f
    );

    /* Corner defense towers */

    addBox(
        -8.0f, 0.8f, -8.0f,
        0.8f, 0.8f, 0.8f,
        0.32f, 0.38f, 0.45f
    );

    addBox(
        8.0f, 0.8f, -8.0f,
        0.8f, 0.8f, 0.8f,
        0.32f, 0.38f, 0.45f
    );

    addBox(
        -8.0f, 0.8f, 8.0f,
        0.8f, 0.8f, 0.8f,
        0.32f, 0.38f, 0.45f
    );

    addBox(
        8.0f, 0.8f, 8.0f,
        0.8f, 0.8f, 0.8f,
        0.32f, 0.38f, 0.45f
    );

    /* Central beacon platform */

    addBox(
        0.0f, 0.12f, 0.0f,
        2.0f, 0.12f, 2.0f,
        0.08f, 0.35f, 0.70f
    );

    addBox(
        0.0f, 0.28f, 0.0f,
        1.35f, 0.06f, 1.35f,
        0.08f, 0.65f, 0.95f
    );

    addBox(
        0.0f, 0.42f, 0.0f,
        0.45f, 0.08f, 0.45f,
        0.15f, 0.85f, 1.0f
    );

    /* Left-side cover */

    addBox(
        -5.0f, 0.55f, 0.0f,
        1.0f, 0.55f, 1.5f,
        0.32f, 0.39f, 0.45f
    );

    addBox(
        -5.0f, 1.15f, 0.0f,
        0.8f, 0.08f, 1.2f,
        0.45f, 0.52f, 0.58f
    );

    /* Right-side cover */

    addBox(
        5.0f, 0.55f, 0.0f,
        1.0f, 0.55f, 1.5f,
        0.32f, 0.39f, 0.45f
    );

    addBox(
        5.0f, 1.15f, 0.0f,
        0.8f, 0.08f, 1.2f,
        0.45f, 0.52f, 0.58f
    );

    /* Additional battlefield barriers */

    addBox(
        -3.5f, 0.45f, -5.0f,
        1.4f, 0.45f, 0.35f,
        0.27f, 0.32f, 0.38f
    );

    addBox(
        3.5f, 0.45f, 5.0f,
        1.4f, 0.45f, 0.35f,
        0.27f, 0.32f, 0.38f
    );

    addBox(
        5.0f, 0.45f, -5.0f,
        0.35f, 0.45f, 1.4f,
        0.27f, 0.32f, 0.38f
    );

    addBox(
        -5.0f, 0.45f, 5.0f,
        0.35f, 0.45f, 1.4f,
        0.27f, 0.32f, 0.38f
    );
}

/* =========================================
   ROBOT 0
   IRONCLAD - SPIDER ASSAULT MECH
   ========================================= */

static void buildIronclad(float x, float y, float z, float s)
{
    addBox(x, y + 0.95f*s, z,
        0.85f*s, 0.35f*s, 0.85f*s,
        0.18f, 0.52f, 0.78f);

    addBox(x, y + 1.05f*s, z - 0.72f*s,
        0.65f*s, 0.24f*s, 0.18f*s,
        0.10f, 0.32f, 0.55f);

    addBox(x, y + 1.34f*s, z,
        0.58f*s, 0.12f*s, 0.58f*s,
        0.12f, 0.34f, 0.58f);

    addBox(x, y + 1.52f*s, z - 0.15f*s,
        0.22f*s, 0.13f*s, 0.22f*s,
        0.10f, 0.85f, 1.0f);

    for (int i = 0; i < 6; i++) {
        float side = (i % 2 == 0) ? -1.0f : 1.0f;
        float row = (float)(i / 2) - 1.0f;

        float hipX = x + side * 0.65f*s;
        float hipZ = z + row * 0.48f*s;

        float kneeX = x + side * 1.25f*s;
        float kneeZ = z + row * 0.75f*s;

        float footX = x + side * 1.55f*s;
        float footZ = z + row * 0.90f*s;

        addBox(hipX, y + 0.95f*s, hipZ,
            0.20f*s, 0.20f*s, 0.20f*s,
            METAL_R, METAL_G, METAL_B);

        addBeam(hipX, y + 0.90f*s, hipZ,
            kneeX, y + 0.55f*s, kneeZ,
            0.13f*s, 0.35f, 0.39f, 0.45f);

        addBox(kneeX, y + 0.55f*s, kneeZ,
            0.19f*s, 0.18f*s, 0.19f*s,
            0.10f, 0.14f, 0.19f);

        addBeam(kneeX, y + 0.55f*s, kneeZ,
            footX, y + 0.12f*s, footZ,
            0.10f*s, 0.45f, 0.50f, 0.56f);

        addBox(footX, y + 0.10f*s, footZ,
            0.20f*s, 0.09f*s, 0.22f*s,
            0.12f, 0.15f, 0.19f);
    }

    addBox(x - 0.48f*s, y + 1.40f*s, z - 0.25f*s,
        0.18f*s, 0.18f*s, 0.32f*s,
        0.13f, 0.16f, 0.20f);

    addBox(x - 0.48f*s, y + 1.40f*s, z - 0.65f*s,
        0.12f*s, 0.12f*s, 0.25f*s,
        LIGHT_R, LIGHT_G, LIGHT_B);

    addBox(x + 0.48f*s, y + 1.40f*s, z - 0.25f*s,
        0.18f*s, 0.18f*s, 0.32f*s,
        0.13f, 0.16f, 0.20f);

    addBox(x + 0.48f*s, y + 1.40f*s, z - 0.65f*s,
        0.12f*s, 0.12f*s, 0.25f*s,
        LIGHT_R, LIGHT_G, LIGHT_B);
}

/* =========================================
   ROBOT 1
   SCORPION - TRACKED COMBAT MECH
   ========================================= */

static void buildScorpion(float x, float y, float z, float s)
{
    addBox(x, y + 0.65f*s, z,
        0.95f*s, 0.35f*s, 1.0f*s,
        0.75f, 0.29f, 0.12f);

    addBox(x, y + 0.70f*s, z - 0.85f*s,
        0.75f*s, 0.28f*s, 0.20f*s,
        0.90f, 0.40f, 0.12f);

    addBox(x - 0.90f*s, y + 0.35f*s, z,
        0.25f*s, 0.32f*s, 1.15f*s,
        0.12f, 0.14f, 0.17f);

    addBox(x + 0.90f*s, y + 0.35f*s, z,
        0.25f*s, 0.32f*s, 1.15f*s,
        0.12f, 0.14f, 0.17f);

    addBox(x - 0.91f*s, y + 0.55f*s, z,
        0.28f*s, 0.12f*s, 0.95f*s,
        0.35f, 0.37f, 0.40f);

    addBox(x + 0.91f*s, y + 0.55f*s, z,
        0.28f*s, 0.12f*s, 0.95f*s,
        0.35f, 0.37f, 0.40f);

    addBox(x, y + 1.15f*s, z + 0.05f*s,
        0.60f*s, 0.28f*s, 0.60f*s,
        0.85f, 0.34f, 0.12f);

    addBox(x, y + 1.43f*s, z + 0.05f*s,
        0.42f*s, 0.10f*s, 0.40f*s,
        0.56f, 0.22f, 0.10f);

    addBox(x, y + 1.20f*s, z - 0.85f*s,
        0.16f*s, 0.16f*s, 0.65f*s,
        0.18f, 0.20f, 0.25f);

    addBox(x, y + 1.20f*s, z - 1.43f*s,
        0.22f*s, 0.20f*s, 0.18f*s,
        0.10f, 0.12f, 0.16f);

    addBox(x + 0.50f*s, y + 1.30f*s, z - 0.35f*s,
        0.15f*s, 0.15f*s, 0.45f*s,
        0.35f, 0.38f, 0.42f);

    addBox(x, y + 0.95f*s, z + 0.85f*s,
        0.45f*s, 0.20f*s, 0.20f*s,
        0.12f, 0.18f, 0.24f);
}

/* =========================================
   ROBOT 2
   BASTION - QUADRUPED DEFENDER
   ========================================= */

static void buildBastion(float x, float y, float z, float s)
{
    addBox(x, y + 1.05f*s, z,
        0.85f*s, 0.42f*s, 1.05f*s,
        0.20f, 0.65f, 0.35f);

    addBox(x, y + 1.15f*s, z - 0.95f*s,
        0.85f*s, 0.42f*s, 0.18f*s,
        0.12f, 0.42f, 0.23f);

    addBox(x, y + 1.52f*s, z,
        0.65f*s, 0.12f*s, 0.75f*s,
        0.14f, 0.48f, 0.27f);

    for (int i = 0; i < 4; i++) {
        float side = (i % 2 == 0) ? -1.0f : 1.0f;
        float front = (i < 2) ? -1.0f : 1.0f;

        float hipX = x + side * 0.62f*s;
        float hipZ = z + front * 0.65f*s;

        float kneeX = x + side * 0.85f*s;
        float kneeZ = z + front * 0.85f*s;

        float footX = x + side * 0.95f*s;
        float footZ = z + front * 1.05f*s;

        addBox(hipX, y + 0.95f*s, hipZ,
            0.23f*s, 0.25f*s, 0.23f*s,
            0.12f, 0.16f, 0.18f);

        addBeam(hipX, y + 0.90f*s, hipZ,
            kneeX, y + 0.52f*s, kneeZ,
            0.20f*s, 0.32f, 0.38f, 0.42f);

        addBox(kneeX, y + 0.52f*s, kneeZ,
            0.23f*s, 0.22f*s, 0.23f*s,
            0.12f, 0.17f, 0.19f);

        addBeam(kneeX, y + 0.52f*s, kneeZ,
            footX, y + 0.12f*s, footZ,
            0.15f*s, 0.42f, 0.47f, 0.48f);

        addBox(footX, y + 0.10f*s, footZ,
            0.28f*s, 0.12f*s, 0.28f*s,
            0.12f, 0.17f, 0.19f);
    }

    addBox(x - 0.92f*s, y + 1.05f*s, z,
        0.12f*s, 0.40f*s, 0.65f*s,
        0.12f, 0.35f, 0.21f);

    addBox(x + 0.92f*s, y + 1.05f*s, z,
        0.12f*s, 0.40f*s, 0.65f*s,
        0.12f, 0.35f, 0.21f);

    addBox(x, y + 1.75f*s, z,
        0.38f*s, 0.22f*s, 0.38f*s,
        0.14f, 0.35f, 0.22f);

    addBox(x, y + 2.00f*s, z - 0.10f*s,
        0.15f*s, 0.10f*s, 0.15f*s,
        0.15f, 0.95f, 0.40f);
}

/* =========================================
   ROBOT 3
   RAVAGER - FLOATING ASSAULT MECH
   ========================================= */

static void buildRavager(float x, float y, float z, float s)
{
    addBox(x, y + 1.25f*s, z,
        0.75f*s, 0.38f*s, 0.80f*s,
        0.65f, 0.20f, 0.58f);

    addBox(x, y + 0.80f*s, z,
        0.50f*s, 0.20f*s, 0.55f*s,
        0.18f, 0.13f, 0.23f);

    addBox(x, y + 1.30f*s, z - 0.72f*s,
        0.55f*s, 0.22f*s, 0.16f*s,
        0.38f, 0.12f, 0.38f);

    addBox(x - 0.95f*s, y + 1.35f*s, z,
        0.32f*s, 0.28f*s, 0.48f*s,
        0.38f, 0.16f, 0.42f);

    addBox(x - 0.95f*s, y + 1.35f*s, z - 0.48f*s,
        0.15f*s, 0.15f*s, 0.35f*s,
        0.16f, 0.18f, 0.22f);

    addBox(x + 0.95f*s, y + 1.35f*s, z,
        0.32f*s, 0.28f*s, 0.48f*s,
        0.38f, 0.16f, 0.42f);

    addBox(x + 0.95f*s, y + 1.35f*s, z - 0.48f*s,
        0.15f*s, 0.15f*s, 0.35f*s,
        0.16f, 0.18f, 0.22f);

    addBeam(x - 0.55f*s, y + 1.20f*s, z,
        x - 0.85f*s, y + 1.25f*s, z,
        0.14f*s, 0.30f, 0.32f, 0.38f);

    addBeam(x + 0.55f*s, y + 1.20f*s, z,
        x + 0.85f*s, y + 1.25f*s, z,
        0.14f*s, 0.30f, 0.32f, 0.38f);

    addBox(x, y + 1.75f*s, z - 0.15f*s,
        0.20f*s, 0.15f*s, 0.20f*s,
        0.10f, 0.90f, 1.0f);

    addBox(x - 0.55f*s, y + 0.60f*s, z + 0.30f*s,
        0.25f*s, 0.16f*s, 0.30f*s,
        0.12f, 0.15f, 0.20f);

    addBox(x + 0.55f*s, y + 0.60f*s, z + 0.30f*s,
        0.25f*s, 0.16f*s, 0.30f*s,
        0.12f, 0.15f, 0.20f);
}

/* =========================================
   ROBOT 4
   TITAN-X - HEAVY SIEGE MECH
   ========================================= */

static void buildTitan(float x, float y, float z, float s)
{
    addBox(x, y + 1.15f*s, z,
        1.05f*s, 0.50f*s, 1.00f*s,
        0.75f, 0.62f, 0.12f);

    addBox(x, y + 1.15f*s, z - 0.95f*s,
        0.85f*s, 0.38f*s, 0.20f*s,
        0.45f, 0.38f, 0.10f);

    addBox(x, y + 1.65f*s, z + 0.05f*s,
        0.75f*s, 0.18f*s, 0.75f*s,
        0.55f, 0.46f, 0.10f);

    addBox(x - 1.05f*s, y + 1.10f*s, z,
        0.18f*s, 0.45f*s, 0.70f*s,
        0.45f, 0.38f, 0.12f);

    addBox(x + 1.05f*s, y + 1.10f*s, z,
        0.18f*s, 0.45f*s, 0.70f*s,
        0.45f, 0.38f, 0.12f);

    for (int i = 0; i < 4; i++) {
        float side = (i % 2 == 0) ? -1.0f : 1.0f;
        float front = (i < 2) ? -1.0f : 1.0f;

        float hipX = x + side * 0.80f*s;
        float hipZ = z + front * 0.65f*s;

        float kneeX = x + side * 1.10f*s;
        float kneeZ = z + front * 0.90f*s;

        float footX = x + side * 1.20f*s;
        float footZ = z + front * 1.05f*s;

        addBox(hipX, y + 0.95f*s, hipZ,
            0.28f*s, 0.28f*s, 0.28f*s,
            0.20f, 0.22f, 0.24f);

        addBeam(hipX, y + 0.90f*s, hipZ,
            kneeX, y + 0.48f*s, kneeZ,
            0.23f*s, 0.38f, 0.40f, 0.43f);

        addBox(kneeX, y + 0.48f*s, kneeZ,
            0.27f*s, 0.25f*s, 0.27f*s,
            0.18f, 0.20f, 0.23f);

        addBeam(kneeX, y + 0.48f*s, kneeZ,
            footX, y + 0.12f*s, footZ,
            0.18f*s, 0.42f, 0.45f, 0.48f);

        addBox(footX, y + 0.10f*s, footZ,
            0.35f*s, 0.13f*s, 0.35f*s,
            0.16f, 0.18f, 0.21f);
    }

    addBox(x - 0.52f*s, y + 1.75f*s, z - 0.65f*s,
        0.20f*s, 0.20f*s, 0.65f*s,
        0.18f, 0.20f, 0.23f);

    addBox(x - 0.52f*s, y + 1.75f*s, z - 1.25f*s,
        0.25f*s, 0.22f*s, 0.18f*s,
        0.10f, 0.12f, 0.15f);

    addBox(x + 0.52f*s, y + 1.75f*s, z - 0.65f*s,
        0.20f*s, 0.20f*s, 0.65f*s,
        0.18f, 0.20f, 0.23f);

    addBox(x + 0.52f*s, y + 1.75f*s, z - 1.25f*s,
        0.25f*s, 0.22f*s, 0.18f*s,
        0.10f, 0.12f, 0.15f);

    addBox(x, y + 2.00f*s, z - 0.20f*s,
        0.20f*s, 0.15f*s, 0.20f*s,
        0.95f, 0.15f, 0.10f);

    addBox(x, y + 1.20f*s, z + 0.95f*s,
        0.65f*s, 0.28f*s, 0.22f*s,
        0.16f, 0.18f, 0.21f);
}

/* =========================================
   ROBOT MODEL SELECTOR
   ========================================= */

static void buildMech(const MechModel *mech)
{
    activeVertices = mechVertices;
    vertexCount = 0;

    float x = mech->x;
    float y = mech->y;
    float z = mech->z;
    float s = mech->scale;

    if (s <= 0.0f)
        s = 1.0f;

    switch (mech->modelType) {
    case 0:
        buildIronclad(x, y, z, s);
        break;

    case 1:
        buildScorpion(x, y, z, s);
        break;

    case 2:
        buildBastion(x, y, z, s);
        break;

    case 3:
        buildRavager(x, y, z, s);
        break;

    case 4:
        buildTitan(x, y, z, s);
        break;

    default:
        buildIronclad(x, y, z, s);
        break;
    }
}

/* =========================================
   CAMERA
   ========================================= */

void cameraInit(Camera3D *camera)
{
    if (!camera)
        return;

    memset(camera, 0, sizeof(Camera3D));

    camera->x = 0;
    camera->y = 5;
    camera->z = 9;

    camera->targetY = 0.8f;
    camera->fieldOfView = 55;

    activeCamera = *camera;
}

void cameraUpdate(
    Camera3D *camera,
    const MechModel *player)
{
    if (!camera || !player)
        return;

    camera->x = player->x;
    camera->y = player->y + 5;
    camera->z = player->z + 9;

    camera->targetX = player->x;
    camera->targetY = player->y + 0.7f;
    camera->targetZ = player->z;

    activeCamera = *camera;
}

/* =========================================
   INITIALIZATION
   ========================================= */

bool graphicsInit(void)
{
    topTarget = NULL;
    shaderDvlb = NULL;
    arenaVertices = NULL;
    mechVertices = NULL;
    activeVertices = NULL;
    citro3dReady = false;

    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE))
        return false;

    citro3dReady = true;

    arenaVertices = linearAlloc(sizeof(Vertex) * MAX_VERTICES);
    mechVertices = linearAlloc(sizeof(Vertex) * MAX_VERTICES);

    if (!arenaVertices || !mechVertices) {
        graphicsExit();
        return false;
    }

    topTarget = C3D_RenderTargetCreate(
        240, 400,
        GPU_RB_RGBA8,
        GPU_RB_DEPTH24_STENCIL8
    );

    if (!topTarget) {
        graphicsExit();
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

    shaderDvlb = DVLB_ParseFile(
        (u32 *)_binary_vshader_shbin_start,
        (u32)(_binary_vshader_shbin_end -
              _binary_vshader_shbin_start)
    );

    if (!shaderDvlb) {
        graphicsExit();
        return false;
    }

    shaderProgramInit(&shaderProgram);

    shaderProgramSetVsh(
        &shaderProgram,
        &shaderDvlb->DVLE[0]
    );

    C3D_BindProgram(&shaderProgram);

    projectionLocation =
        shaderInstanceGetUniformLocation(
            shaderProgram.vertexShader,
            "projection"
        );

    modelViewLocation =
        shaderInstanceGetUniformLocation(
            shaderProgram.vertexShader,
            "modelView"
        );

    C3D_DepthTest(true, GPU_GEQUAL, GPU_WRITE_ALL);
    C3D_CullFace(GPU_CULL_NONE);

    Mtx_PerspTilt(
        &projection,
        C3D_AngleFromDegrees(55),
        400.0f / 240.0f,
        0.1f, 100.0f, false
    );

    cameraInit(&activeCamera);

    return true;
}

/* =========================================
   DRAW VERTICES
   ========================================= */

static void drawVertices(Vertex *buffer, int count)
{
    if (!buffer || count <= 0)
        return;

    C3D_BufInfo bufferInfo;
    C3D_AttrInfo attributeInfo;

    BufInfo_Init(&bufferInfo);

    BufInfo_Add(
        &bufferInfo,
        buffer,
        sizeof(Vertex),
        2,
        0x10
    );

    AttrInfo_Init(&attributeInfo);

    AttrInfo_AddLoader(
        &attributeInfo,
        0,
        GPU_FLOAT,
        3
    );

    AttrInfo_AddLoader(
        &attributeInfo,
        1,
        GPU_FLOAT,
        3
    );

    C3D_SetBufInfo(&bufferInfo);
    C3D_SetAttrInfo(&attributeInfo);

    C3D_FVec cameraPosition = {
        .x = activeCamera.x,
        .y = activeCamera.y,
        .z = activeCamera.z,
        .w = 1.0f
    };

    C3D_FVec cameraTarget = {
        .x = activeCamera.targetX,
        .y = activeCamera.targetY,
        .z = activeCamera.targetZ,
        .w = 1.0f
    };

    C3D_FVec cameraUp = {
        .x = 0.0f,
        .y = 1.0f,
        .z = 0.0f,
        .w = 0.0f
    };

    Mtx_LookAt(
        &viewMatrix,
        cameraPosition,
        cameraTarget,
        cameraUp,
        false
    );

    Mtx_Identity(&modelMatrix);

    Mtx_Multiply(
        &combinedMatrix,
        &viewMatrix,
        &modelMatrix
    );

    C3D_FVUnifMtx4x4(
        GPU_VERTEX_SHADER,
        projectionLocation,
        &projection
    );

    C3D_FVUnifMtx4x4(
        GPU_VERTEX_SHADER,
        modelViewLocation,
        &combinedMatrix
    );

    C3D_DrawArrays(
        GPU_TRIANGLES,
        0,
        count
    );
}

/* =========================================
   DRAW FUNCTIONS
   ========================================= */

void graphicsDrawArena(const Arena3D *arena)
{
    if (!arena || !arenaVertices)
        return;

    buildArena(arena);

    int count = vertexCount;

    drawVertices(arenaVertices, count);
}

void graphicsDrawMech(const MechModel *mech)
{
    if (!mech || !mechVertices)
        return;

    buildMech(mech);

    int count = vertexCount;

    drawVertices(mechVertices, count);
}

/* =========================================
   FRAME
   ========================================= */

void graphicsBeginFrame(void)
{
    if (!topTarget)
        return;

    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

    C3D_RenderTargetClear(
        topTarget,
        C3D_CLEAR_ALL,
        0x263647FF,
        0
    );

    C3D_FrameDrawOn(topTarget);
}

void graphicsEndFrame(void)
{
    C3D_FrameEnd(0);
}

/* =========================================
   SHUTDOWN
   ========================================= */

void graphicsExit(void)
{
    if (shaderDvlb) {
        shaderProgramFree(&shaderProgram);
        DVLB_Free(shaderDvlb);
        shaderDvlb = NULL;
    }

    if (topTarget) {
        C3D_RenderTargetDelete(topTarget);
        topTarget = NULL;
    }

    if (arenaVertices) {
        linearFree(arenaVertices);
        arenaVertices = NULL;
    }

    if (mechVertices) {
        linearFree(mechVertices);
        mechVertices = NULL;
    }

    activeVertices = NULL;

    if (citro3dReady) {
        C3D_Fini();
        citro3dReady = false;
    }
}
