
#include "graphics.h"
#include <math.h>
#include <string.h>

/* =========================================
   MECH ARENA 3DS - FIRST 3D SCENE
   ========================================= */

typedef struct {
    float x, y, z;
    float r, g, b, a;
} Vertex;

#define MAX_ARENA_VERTS 500
#define MAX_MECH_VERTS  600

static C3D_RenderTarget *topTarget = NULL;
static C3D_Mtx projection;
static C3D_Mtx viewMatrix;

static DVLB_s *vertexShader = NULL;
static shaderProgram_s shaderProgram;

static int uLocProjection;
static int uLocModelView;

static bool shaderLoaded = false;

static Vertex arenaVertices[MAX_ARENA_VERTS];
static Vertex mechVertices[MAX_MECH_VERTS];

static int arenaVertexCount = 0;
static int mechVertexCount = 0;

static void *arenaBuffer = NULL;
static void *mechBuffer = NULL;

static Camera3D renderCamera;

/* =========================================
   ADD A COLORED FACE
   ========================================= */

static void addFace(
    Vertex *vertices,
    int *count,
    const float points[4][3],
    float r, float g, float b
) {
    const int order[6] = {0, 1, 2, 0, 2, 3};

    for (int i = 0; i < 6; i++) {
        int p = order[i];

        vertices[*count] = (Vertex) {
            points[p][0],
            points[p][1],
            points[p][2],
            r, g, b, 1.0f
        };

        (*count)++;
    }
}

/* =========================================
   BUILD A BOX FROM 3D TRIANGLES
   ========================================= */

static void addBox(
    Vertex *vertices,
    int *count,
    float x, float y, float z,
    float sx, float sy, float sz,
    float r, float g, float b
) {
    float p[8][3] = {
        {x-sx, y-sy, z-sz},
        {x+sx, y-sy, z-sz},
        {x+sx, y+sy, z-sz},
        {x-sx, y+sy, z-sz},

        {x-sx, y-sy, z+sz},
        {x+sx, y-sy, z+sz},
        {x+sx, y+sy, z+sz},
        {x-sx, y+sy, z+sz}
    };

    const int faces[6][4] = {
        {4, 5, 6, 7},
        {1, 0, 3, 2},
        {0, 4, 7, 3},
        {5, 1, 2, 6},
        {3, 7, 6, 2},
        {0, 1, 5, 4}
    };

    const float shade[6] = {
        1.0f, 0.65f, 0.75f,
        0.85f, 1.15f, 0.45f
    };

    for (int f = 0; f < 6; f++) {
        float quad[4][3];

        for (int i = 0; i < 4; i++) {
            int index = faces[f][i];

            quad[i][0] = p[index][0];
            quad[i][1] = p[index][1];
            quad[i][2] = p[index][2];
        }

        addFace(
            vertices,
            count,
            quad,
            r * shade[f],
            g * shade[f],
            b * shade[f]
        );
    }
}

/* =========================================
   BUILD ARENA
   ========================================= */

static void buildArena(void)
{
    arenaVertexCount = 0;

    /* Main arena floor */
    addBox(
        arenaVertices, &arenaVertexCount,
        0.0f, -0.15f, 0.0f,
        9.0f, 0.15f, 9.0f,
        0.20f, 0.24f, 0.29f
    );

    /* Arena boundaries */
    addBox(
        arenaVertices, &arenaVertexCount,
        0.0f, 0.45f, -9.0f,
        9.0f, 0.60f, 0.20f,
        0.30f, 0.34f, 0.40f
    );

    addBox(
        arenaVertices, &arenaVertexCount,
        0.0f, 0.45f, 9.0f,
        9.0f, 0.60f, 0.20f,
        0.30f, 0.34f, 0.40f
    );

    addBox(
        arenaVertices, &arenaVertexCount,
        -9.0f, 0.45f, 0.0f,
        0.20f, 0.60f, 9.0f,
        0.30f, 0.34f, 0.40f
    );

    addBox(
        arenaVertices, &arenaVertexCount,
        9.0f, 0.45f, 0.0f,
        0.20f, 0.60f, 9.0f,
        0.30f, 0.34f, 0.40f
    );

    /* Cover structures */
    addBox(
        arenaVertices, &arenaVertexCount,
        -3.0f, 0.65f, -2.0f,
        1.0f, 0.65f, 1.0f,
        0.38f, 0.43f, 0.50f
    );

    addBox(
        arenaVertices, &arenaVertexCount,
        3.0f, 0.65f, 2.0f,
        1.0f, 0.65f, 1.0f,
        0.38f, 0.43f, 0.50f
    );

    addBox(
        arenaVertices, &arenaVertexCount,
        -4.5f, 0.45f, 3.5f,
        0.8f, 0.45f, 0.8f,
        0.27f, 0.34f, 0.42f
    );

    addBox(
        arenaVertices, &arenaVertexCount,
        4.5f, 0.45f, -3.5f,
        0.8f, 0.45f, 0.8f,
        0.27f, 0.34f, 0.42f
    );
}

/* =========================================
   BUILD SIX-LEGGED MECH
   ========================================= */

static void buildMech(void)
{
    mechVertexCount = 0;

    /* Main armored chassis */
    addBox(
        mechVertices, &mechVertexCount,
        0.0f, 1.05f, 0.0f,
        0.95f, 0.35f, 1.15f,
        0.12f, 0.32f, 0.58f
    );

    /* Upper armored shell */
    addBox(
        mechVertices, &mechVertexCount,
        0.0f, 1.48f, -0.10f,
        0.65f, 0.18f, 0.75f,
        0.18f, 0.42f, 0.72f
    );

    /* Front sensor housing */
    addBox(
        mechVertices, &mechVertexCount,
        0.0f, 1.25f, 1.05f,
        0.35f, 0.16f, 0.20f,
        0.35f, 0.65f, 0.90f
    );

    /* Six mechanical legs */
    for (int side = -1; side <= 1; side++) {
        for (int direction = -1; direction <= 1;
             direction += 2) {

            float x = (float)side * 1.05f;
            float z = (float)direction * 0.65f;

            /* Leg upper segment */
            addBox(
                mechVertices, &mechVertexCount,
                x, 0.65f, z,
                0.62f, 0.13f, 0.16f,
                0.16f, 0.22f, 0.32f
            );

            /* Foot section */
            addBox(
                mechVertices, &mechVertexCount,
                x + (float)side * 0.48f,
                0.22f,
                z + (float)direction * 0.15f,
                0.18f, 0.20f, 0.22f,
                0.28f, 0.34f, 0.43f
            );
        }
    }
}

/* =========================================
   DRAW A VERTEX BUFFER
   ========================================= */

static void drawBuffer(
    void *buffer,
    int vertexCount
) {
    if (!buffer || vertexCount <= 0 || !shaderLoaded)
        return;

    C3D_Mtx modelView;

    Mtx_LookAt(
        &modelView,
        FVec3_New(
            renderCamera.x,
            renderCamera.y,
            renderCamera.z
        ),
        FVec3_New(
            renderCamera.targetX,
            renderCamera.targetY,
            renderCamera.targetZ
        ),
        FVec3_New(0.0f, 1.0f, 0.0f),
        false
    );

    C3D_BindProgram(&shaderProgram);

    C3D_FVUnifMtx4x4(
        GPU_VERTEX_SHADER,
        uLocProjection,
        &projection
    );

    C3D_FVUnifMtx4x4(
        GPU_VERTEX_SHADER,
        uLocModelView,
        &modelView
    );

    C3D_BufInfo *bufInfo = C3D_GetBufInfo();

    BufInfo_Init(bufInfo);

    BufInfo_Add(
        bufInfo,
        buffer,
        sizeof(Vertex),
        2,
        0x10
    );

    C3D_DrawArrays(
        GPU_TRIANGLES,
        0,
        vertexCount
    );
}

/* =========================================
   GRAPHICS INITIALIZATION
   ========================================= */

bool graphicsInit(void)
{
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE))
        return false;

    vertexShader = DVLB_ParseFile(
        (u32 *)_binary_vshader_shbin_start,
        (u32)(_binary_vshader_shbin_end -
              _binary_vshader_shbin_start)
    );

    if (!vertexShader) {
        C3D_Fini();
        return false;
    }

    shaderProgramInit(&shaderProgram);

    shaderProgramSetVsh(
        &shaderProgram,
        &vertexShader->DVLE[0]
    );

    C3D_BindProgram(&shaderProgram);

    shaderLoaded = true;

    uLocProjection = shaderInstanceGetUniformLocation(
        shaderProgram.vertexShader,
        "projection"
    );

    uLocModelView = shaderInstanceGetUniformLocation(
        shaderProgram.vertexShader,
        "modelView"
    );

    if (uLocProjection < 0 || uLocModelView < 0) {
        graphicsExit();
        return false;
    }

    /* Vertex attributes */
    C3D_AttrInfo *attrInfo = C3D_GetAttrInfo();

    AttrInfo_Init(attrInfo);
    AttrInfo_AddLoader(attrInfo, 0, GPU_FLOAT, 3);
    AttrInfo_AddLoader(attrInfo, 1, GPU_FLOAT, 4);

    /* Display vertex colors */
    C3D_TexEnv *env = C3D_GetTexEnv(0);

    C3D_TexEnvInit(env);
    C3D_TexEnvSrc(
        env,
        C3D_Both,
        GPU_PRIMARY_COLOR,
        0,
        0
    );
    C3D_TexEnvFunc(env, C3D_Both, GPU_REPLACE);

    /* Projection */
    Mtx_PerspTilt(
        &projection,
        C3D_AngleFromDegrees(55.0f),
        400.0f / 240.0f,
        0.1f,
        100.0f,
        false
    );

    /* Camera */
    cameraInit(&renderCamera);

    /* Build geometry */
    buildArena();
    buildMech();

    arenaBuffer = linearAlloc(
        sizeof(arenaVertices[0]) * arenaVertexCount
    );

    mechBuffer = linearAlloc(
        sizeof(mechVertices[0]) * mechVertexCount
    );

    if (!arenaBuffer || !mechBuffer) {
        graphicsExit();
        return false;
    }

    memcpy(
        arenaBuffer,
        arenaVertices,
        sizeof(arenaVertices[0]) * arenaVertexCount
    );

    memcpy(
        mechBuffer,
        mechVertices,
        sizeof(mechVertices[0]) * mechVertexCount
    );

    /* Render target */
    topTarget = C3D_RenderTargetCreate(
        240,
        400,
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

    C3D_DepthTest(
        true,
        GPU_GEQUAL,
        GPU_WRITE_ALL
    );

    C3D_CullFace(GPU_CULL_NONE);

    return true;
}

/* =========================================
   SHUTDOWN
   ========================================= */

void graphicsExit(void)
{
    if (arenaBuffer) {
        linearFree(arenaBuffer);
        arenaBuffer = NULL;
    }

    if (mechBuffer) {
        linearFree(mechBuffer);
        mechBuffer = NULL;
    }

    if (topTarget) {
        C3D_RenderTargetDelete(topTarget);
        topTarget = NULL;
    }

    if (shaderLoaded) {
        shaderProgramFree(&shaderProgram);
        shaderLoaded = false;
    }

    if (vertexShader) {
        DVLB_Free(vertexShader);
        vertexShader = NULL;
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

    camera->targetY = 0.5f;
    camera->fieldOfView = 55.0f;
}

void cameraUpdate(
    Camera3D *camera,
    const MechModel *player
) {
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
   DRAW ARENA
   ========================================= */

void graphicsDrawArena(const Arena3D *arena)
{
    if (!arena)
        return;

    drawBuffer(
        arenaBuffer,
        arenaVertexCount
    );
}

/* =========================================
   DRAW MECH
   ========================================= */

void graphicsDrawMech(const MechModel *mech)
{
    if (!mech)
        return;

    drawBuffer(
        mechBuffer,
        mechVertexCount
    );
}

/* =========================================
   FRAME START
   ========================================= */

void graphicsBeginFrame(void)
{
    if (!topTarget)
        return;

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
