#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspgu.h>
#include <pspgum.h>
#include <stdlib.h>
#include <string.h>

#include "survivor.h"

#define MAX_MODEL_VERTICES 20000

typedef struct {
    float position[3];
    float normal[3];
    unsigned char color[4];
} D01Vertex;

typedef struct {
    unsigned int color;
    float nx, ny, nz;
    float x, y, z;
} GUVertex;

static GUVertex *modelVertices = NULL;
static unsigned int modelVertexCount = 0;

int loadSurvivor(const char *path) {
    SceUID file = sceIoOpen(path, PSP_O_RDONLY, 0777);

    if (file < 0)
        return 0;

    unsigned char header[12];

    if (sceIoRead(file, header, 12) != 12) {
        sceIoClose(file);
        return 0;
    }

    if (memcmp(header, "D01M", 4) != 0) {
        sceIoClose(file);
        return 0;
    }

    unsigned int version;
    unsigned int count;

    memcpy(&version, header + 4, 4);
    memcpy(&count, header + 8, 4);

    if (version != 1 || count == 0 ||
        count > MAX_MODEL_VERTICES || count % 3 != 0) {
        sceIoClose(file);
        return 0;
    }

    modelVertices = malloc(sizeof(GUVertex) * count);

    if (!modelVertices) {
        sceIoClose(file);
        return 0;
    }

    unsigned int i;

    for (i = 0; i < count; i++) {
        D01Vertex source;

        if (sceIoRead(file, &source, sizeof(D01Vertex))
            != sizeof(D01Vertex)) {
            free(modelVertices);
            modelVertices = NULL;
            sceIoClose(file);
            return 0;
        }

        GUVertex *target = &modelVertices[i];

        target->color =
            ((unsigned int)source.color[3] << 24) |
            ((unsigned int)source.color[2] << 16) |
            ((unsigned int)source.color[1] << 8) |
            (unsigned int)source.color[0];

        target->nx = source.normal[0];
        target->ny = source.normal[1];
        target->nz = source.normal[2];

        target->x = source.position[0];
        target->y = source.position[1];
        target->z = source.position[2];
    }

    sceIoClose(file);

    modelVertexCount = count;

    return 1;
}

void drawSurvivor(void) {
    if (!modelVertices || modelVertexCount == 0)
        return;

    sceGumDrawArray(
        GU_TRIANGLES,
        GU_COLOR_8888 |
        GU_NORMAL_32BITF |
        GU_VERTEX_32BITF |
        GU_TRANSFORM_3D,
        modelVertexCount,
        0,
        modelVertices
    );
}

void unloadSurvivor(void) {
    if (modelVertices) {
        free(modelVertices);
        modelVertices = NULL;
    }

    modelVertexCount = 0;
}
