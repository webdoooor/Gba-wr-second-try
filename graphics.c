#include "graphics.h"
#include <math.h>
#include <string.h>

/* =========================================
   EMBEDDED VERTEX SHADER
   ========================================= */

extern const unsigned char _binary_vshader_shbin_start[];
extern const unsigned char _binary_vshader_shbin_end[];

/* =========================================
   MECH ARENA 3DS
   GRAPHICS ENGINE
   ========================================= */

static C3D_RenderTarget *topTarget;
static C3D_Mtx projection;
static C3D_Mtx viewMatrix;

/* Keep the rest of your existing graphics.c
   code below this section unchanged. */
