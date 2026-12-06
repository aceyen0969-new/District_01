
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspgu.h>
#include <pspgum.h>
#include <stdlib.h>
#include <string.h>

#include "survivor.h"

#define MAX_MODEL_VERTICES 20000
#define MAX_ANIMATION_FRAMES 64
#define MAX_ANIMATION_BYTES (8 * 1024 * 1024)
#define FRAME_DURATION_US 41666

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

static GUVertex *animationVertices = NULL;
static unsigned int animationVertexCount = 0;
static unsigned int animationFrameCount = 0;
static unsigned int currentAnimationFrame = 0;
static unsigned int lastAnimationTime = 0;
static int animationMoving = 0;

static unsigned int convertColor(const unsigned char *color) {
    return ((unsigned int)color[3] << 24) |
           ((unsigned int)color[2] << 16) |
           ((unsigned int)color[1] << 8) |
           (unsigned int)color[0];
}

static void convertVertex(GUVertex *target, const D01Vertex *source) {
    target->color = convertColor(source->color);

    target->nx = source->normal[0];
    target->ny = source->normal[1];
    target->nz = source->normal[2];

    target->x = source->position[0];
    target->y = source->position[1];
    target->z = source->position[2];
}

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

    GUVertex *vertices = malloc(sizeof(GUVertex) * count);

    if (!vertices) {
        sceIoClose(file);
        return 0;
    }

    unsigned int i;

    for (i = 0; i < count; i++) {
        D01Vertex source;

        if (sceIoRead(file, &source, sizeof(D01Vertex))
            != sizeof(D01Vertex)) {
            free(vertices);
            sceIoClose(file);
            return 0;
        }

        convertVertex(&vertices[i], &source);
    }

    sceIoClose(file);

    if (modelVertices)
        free(modelVertices);

    modelVertices = vertices;
    modelVertexCount = count;

    return 1;
}

int loadSurvivorAnimation(const char *path) {
    SceUID file = sceIoOpen(path, PSP_O_RDONLY, 0777);

    if (file < 0)
        return 0;

    unsigned char header[16];

    if (sceIoRead(file, header, 16) != 16) {
        sceIoClose(file);
        return 0;
    }

    if (memcmp(header, "D01A", 4) != 0) {
        sceIoClose(file);
        return 0;
    }

    unsigned int version;
    unsigned int frames;
    unsigned int count;

    memcpy(&version, header + 4, 4);
    memcpy(&frames, header + 8, 4);
    memcpy(&count, header + 12, 4);

    if (version != 1 ||
        frames == 0 ||
        frames > MAX_ANIMATION_FRAMES ||
        count == 0 ||
        count > MAX_MODEL_VERTICES ||
        count % 3 != 0) {
        sceIoClose(file);
        return 0;
    }

    unsigned int totalVertices = frames * count;
    unsigned int totalBytes = totalVertices * sizeof(GUVertex);

    if (totalBytes > MAX_ANIMATION_BYTES) {
        sceIoClose(file);
        return 0;
    }

    GUVertex *vertices = malloc(totalBytes);

    if (!vertices) {
        sceIoClose(file);
        return 0;
    }

    unsigned int i;

    for (i = 0; i < totalVertices; i++) {
        D01Vertex source;

        if (sceIoRead(file, &source, sizeof(D01Vertex))
            != sizeof(D01Vertex)) {
            free(vertices);
            sceIoClose(file);
            return 0;
        }

        convertVertex(&vertices[i], &source);
    }

    sceIoClose(file);

    if (animationVertices)
        free(animationVertices);

    animationVertices = vertices;
    animationVertexCount = count;
    animationFrameCount = frames;
    currentAnimationFrame = 0;
    animationMoving = 0;
    lastAnimationTime = sceKernelGetSystemTimeLow();

    return 1;
}

void setSurvivorMoving(int moving) {
    moving = moving ? 1 : 0;

    if (moving && !animationMoving) {
        lastAnimationTime = sceKernelGetSystemTimeLow();
    }

    if (!moving && animationMoving) {
        currentAnimationFrame = 0;
    }

    animationMoving = moving;
}

void updateSurvivorAnimation(void) {
    if (!animationVertices ||
        !animationMoving ||
        animationFrameCount < 2)
        return;

    unsigned int now = sceKernelGetSystemTimeLow();
    unsigned int elapsed = now - lastAnimationTime;

    if (elapsed >= FRAME_DURATION_US) {
        unsigned int steps = elapsed / FRAME_DURATION_US;

        currentAnimationFrame =
            (currentAnimationFrame + steps) % animationFrameCount;

        lastAnimationTime += steps * FRAME_DURATION_US;
    }
}

void drawSurvivor(void) {
    GUVertex *vertices = modelVertices;
    unsigned int count = modelVertexCount;

    if (animationVertices && animationVertexCount > 0) {
        vertices = animationVertices +
            currentAnimationFrame * animationVertexCount;

        count = animationVertexCount;
    }

    if (!vertices || count == 0)
        return;

    sceGumDrawArray(
        GU_TRIANGLES,
        GU_COLOR_8888 |
        GU_NORMAL_32BITF |
        GU_VERTEX_32BITF |
        GU_TRANSFORM_3D,
        count,
        0,
        vertices
    );
}

void unloadSurvivor(void) {
    if (modelVertices) {
        free(modelVertices);
        modelVertices = NULL;
    }

    if (animationVertices) {
        free(animationVertices);
        animationVertices = NULL;
    }

    modelVertexCount = 0;
    animationVertexCount = 0;
    animationFrameCount = 0;
    currentAnimationFrame = 0;
    animationMoving = 0;
}
