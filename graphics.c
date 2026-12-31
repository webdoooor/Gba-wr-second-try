
#include "graphics.h"
#include <math.h>
#include <string.h>

extern const unsigned char _binary_vshader_shbin_start[];
extern const unsigned char _binary_vshader_shbin_end[];

#define MAX_VERTICES 1200

typedef struct {
    float x, y, z;
    float r, g, b;
} Vertex;

static C3D_RenderTarget *topTarget;
static DVLB_s *shaderDvlb;
static shaderProgram_s shaderProgram;

static int projectionLocation;
static int modelViewLocation;

static C3D_Mtx projection;
static C3D_Mtx viewMatrix;
static C3D_Mtx modelMatrix;
static C3D_Mtx combinedMatrix;

static Vertex vertices[MAX_VERTICES];
static int vertexCount;

static Camera3D activeCamera;

/* =========================================
   VERTEX CREATION
   ========================================= */

static void addVertex(
    float x, float y, float z,
    float r, float g, float b)
{
    if (vertexCount >= MAX_VERTICES)
        return;

    vertices[vertexCount++] = (Vertex){
        x, y, z, r, g, b
    };
}

static void addTriangle(Vertex a, Vertex b, Vertex c)
{
    addVertex(a.x,a.y,a.z,a.r,a.g,a.b);
    addVertex(b.x,b.y,b.z,b.r,b.g,b.b);
    addVertex(c.x,c.y,c.z,c.r,c.g,c.b);
}

static void addBox(
    float x, float y, float z,
    float sx, float sy, float sz,
    float r, float g, float b)
{
    float x0 = x-sx, x1 = x+sx;
    float y0 = y-sy, y1 = y+sy;
    float z0 = z-sz, z1 = z+sz;

    Vertex p[8] = {
        {x0,y0,z0,r,g,b},
        {x1,y0,z0,r,g,b},
        {x1,y1,z0,r,g,b},
        {x0,y1,z0,r,g,b},
        {x0,y0,z1,r,g,b},
        {x1,y0,z1,r,g,b},
        {x1,y1,z1,r,g,b},
        {x0,y1,z1,r,g,b}
    };

    int faces[12][3] = {
        {0,1,2},{0,2,3},
        {4,6,5},{4,7,6},
        {0,4,5},{0,5,1},
        {3,2,6},{3,6,7},
        {0,3,7},{0,7,4},
        {1,5,6},{1,6,2}
    };

    for (int i=0; i<12; i++)
        addTriangle(
            p[faces[i][0]],
            p[faces[i][1]],
            p[faces[i][2]]);
}

/* =========================================
   ARENA
   ========================================= */

static void buildArena(const Arena3D *arena)
{
    vertexCount = 0;

    float w = arena->width*0.5f;
    float d = arena->depth*0.5f;

    addBox(0,-0.25f,0,w,0.25f,d,
           0.20f,0.25f,0.29f);

    addBox(-w+1.5f,0.8f,-d+1.5f,
           1,0.8f,1,0.30f,0.36f,0.42f);

    addBox(w-1.5f,0.8f,-d+1.5f,
           1,0.8f,1,0.30f,0.36f,0.42f);

    addBox(-w+1.5f,0.8f,d-1.5f,
           1,0.8f,1,0.30f,0.36f,0.42f);

    addBox(w-1.5f,0.8f,d-1.5f,
           1,0.8f,1,0.30f,0.36f,0.42f);

    addBox(0,0.1f,0,2,0.1f,2,
           0.1f,0.65f,0.9f);
}

/* =========================================
   SIX-LEGGED MECH
   ========================================= */

static void buildMech(const MechModel *mech)
{
    vertexCount = 0;

    float x=mech->x;
    float y=mech->y;
    float z=mech->z;
    float s=mech->scale;

    float r=0.20f,g=0.55f,b=0.85f;

    if (mech->modelType==1) {
        r=0.85f; g=0.35f; b=0.15f;
    } else if (mech->modelType==2) {
        r=0.25f; g=0.75f; b=0.35f;
    } else if (mech->modelType==3) {
        r=0.75f; g=0.25f; b=0.65f;
    } else if (mech->modelType==4) {
        r=0.85f; g=0.75f; b=0.20f;
    }

    addBox(x,y+0.9f*s,z,
           0.85f*s,0.35f*s,0.7f*s,r,g,b);

    addBox(x,y+1.3f*s,z,
           0.55f*s,0.15f*s,0.5f*s,
           r*0.65f,g*0.65f,b*0.65f);

    for (int i=0;i<6;i++) {
        float side=(i%2==0)?-1.0f:1.0f;
        float row=(float)(i/2)-1.0f;

        float lx=x+side*1.0f*s;
        float lz=z+row*0.75f*s;

        addBox(lx,y+0.35f*s,lz,
               0.55f*s,0.10f*s,0.12f*s,
               0.32f,0.36f,0.42f);

        addBox(lx+side*0.4f*s,y+0.12f*s,lz,
               0.12f*s,0.22f*s,0.12f*s,
               0.42f,0.45f,0.50f);
    }

    addBox(x,y+1.65f*s,z,
           0.18f*s,0.18f*s,0.18f*s,
           0.15f,0.17f,0.20f);

    addBox(x,y+1.85f*s,z-0.35f*s,
           0.12f*s,0.10f*s,0.45f*s,
           0.75f,0.78f,0.82f);
}

/* =========================================
   CAMERA
   ========================================= */

void cameraInit(Camera3D *camera)
{
    if (!camera) return;

    memset(camera,0,sizeof(Camera3D));

    camera->x=0;
    camera->y=5;
    camera->z=9;
    camera->targetY=0.8f;
    camera->fieldOfView=55;

    activeCamera=*camera;
}

void cameraUpdate(Camera3D *camera,const MechModel *player)
{
    if (!camera || !player) return;

    camera->x=player->x;
    camera->y=player->y+5;
    camera->z=player->z+9;

    camera->targetX=player->x;
    camera->targetY=player->y+0.7f;
    camera->targetZ=player->z;

    activeCamera=*camera;
}

/* =========================================
   INITIALIZATION
   ========================================= */

bool graphicsInit(void)
{
    topTarget=NULL;
    shaderDvlb=NULL;

    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE))
        return false;

    topTarget=C3D_RenderTargetCreate(
        240,400,
        GPU_RB_RGBA8,
        GPU_RB_DEPTH24_STENCIL8);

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
        GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO));

    shaderDvlb=DVLB_ParseFile(
        (u32 *)_binary_vshader_shbin_start,
        (u32)(_binary_vshader_shbin_end-
              _binary_vshader_shbin_start));

    if (!shaderDvlb) {
        graphicsExit();
        return false;
    }

    shaderProgramInit(&shaderProgram);

    shaderProgramSetVsh(
        &shaderProgram,
        &shaderDvlb->DVLE[0]);

    C3D_BindProgram(&shaderProgram);

    projectionLocation=
        shaderInstanceGetUniformLocation(
            shaderProgram.vertexShader,
            "projection");

    modelViewLocation=
        shaderInstanceGetUniformLocation(
            shaderProgram.vertexShader,
            "modelView");

    C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_ALL);
    C3D_CullFace(GPU_CULL_NONE);

    Mtx_PerspTilt(
        &projection,
        C3D_AngleFromDegrees(55),
        400.0f/240.0f,
        0.1f,100.0f,false);

    return true;
}

/* =========================================
   DRAW VERTICES
   ========================================= */

static void drawVertices(void)
{
    if (vertexCount<=0) return;

    C3D_BufInfo bufferInfo;
    C3D_AttrInfo attributeInfo;

    BufInfo_Init(&bufferInfo);

    BufInfo_Add(
        &bufferInfo,
        vertices,
        sizeof(Vertex),
        2,0x10);

    AttrInfo_Init(&attributeInfo);

    AttrInfo_AddLoader(&attributeInfo,0,GPU_FLOAT,3);
    AttrInfo_AddLoader(&attributeInfo,1,GPU_FLOAT,3);

    C3D_SetBufInfo(&bufferInfo);
    C3D_SetAttrInfo(&attributeInfo);

    C3D_FVec cameraPosition = {
        .x=activeCamera.x,
        .y=activeCamera.y,
        .z=activeCamera.z,
        .w=1.0f
    };

    C3D_FVec cameraTarget = {
        .x=activeCamera.targetX,
        .y=activeCamera.targetY,
        .z=activeCamera.targetZ,
        .w=1.0f
    };

    C3D_FVec cameraUp = {
        .x=0.0f,
        .y=1.0f,
        .z=0.0f,
        .w=0.0f
    };

    Mtx_LookAt(
        &viewMatrix,
        cameraPosition,
        cameraTarget,
        cameraUp,
        false
    );

    Mtx_Identity(&modelMatrix);
    Mtx_Multiply(&combinedMatrix,&viewMatrix,&modelMatrix);

    C3D_FVUnifMtx4x4(
        GPU_VERTEX_SHADER,
        projectionLocation,
        &projection);

    C3D_FVUnifMtx4x4(
        GPU_VERTEX_SHADER,
        modelViewLocation,
        &combinedMatrix);

    C3D_DrawArrays(GPU_TRIANGLES,0,vertexCount);
}

/* =========================================
   DRAW FUNCTIONS
   ========================================= */

void graphicsDrawArena(const Arena3D *arena)
{
    if (!arena) return;

    buildArena(arena);
    drawVertices();
}

void graphicsDrawMech(const MechModel *mech)
{
    if (!mech) return;

    buildMech(mech);
    drawVertices();
}

/* =========================================
   FRAME
   ========================================= */

void graphicsBeginFrame(void)
{
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

    C3D_RenderTargetClear(
        topTarget,
        C3D_CLEAR_ALL,
        0x263647FF,
        0);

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
        shaderDvlb=NULL;
    }

    if (topTarget) {
        C3D_RenderTargetDelete(topTarget);
        topTarget=NULL;
    }

    C3D_Fini();
}
