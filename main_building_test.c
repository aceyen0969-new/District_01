
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>

PSP_MODULE_INFO("District 01", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUFFER_WIDTH 512

static unsigned int __attribute__((aligned(16))) displayList[262144];

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

static Vertex ground[] = {
    {0xFF55585A, -15,-1, 15},
    {0xFF55585A, 15,-1, 15},
    {0xFF55585A, 15,-1,-15},
    {0xFF55585A, -15,-1, 15},
    {0xFF55585A, 15,-1,-15},
    {0xFF55585A, -15,-1,-15}
};

static Vertex buildings[] = {
    {0xFF77716A,-4,-1,1},{0xFF77716A,-1,-1,1},{0xFF77716A,-1,3,1},
    {0xFF77716A,-4,-1,1},{0xFF77716A,-1,3,1},{0xFF77716A,-4,3,1},

    {0xFF66605A,1,-1,-2},{0xFF66605A,4,-1,-2},{0xFF66605A,4,4,-2},
    {0xFF66605A,1,-1,-2},{0xFF66605A,4,4,-2},{0xFF66605A,1,4,-2},

    {0xFF81776D,-8,-1,-7},{0xFF81776D,-5,-1,-7},{0xFF81776D,-5,5,-7},
    {0xFF81776D,-8,-1,-7},{0xFF81776D,-5,5,-7},{0xFF81776D,-8,5,-7},

    {0xFF77736B,5,-1,5},{0xFF77736B,9,-1,5},{0xFF77736B,9,3,5},
    {0xFF77736B,5,-1,5},{0xFF77736B,9,3,5},{0xFF77736B,5,3,5}
};

int main(void) {
    void *drawBuffer = guGetStaticVramBuffer(BUFFER_WIDTH, SCREEN_HEIGHT, GU_PSM_8888);
    void *displayBuffer = guGetStaticVramBuffer(BUFFER_WIDTH, SCREEN_HEIGHT, GU_PSM_8888);
    void *depthBuffer = guGetStaticVramBuffer(BUFFER_WIDTH, SCREEN_HEIGHT, GU_PSM_4444);

    sceGuInit();
    sceGuStart(GU_DIRECT, displayList);

    sceGuDrawBuffer(GU_PSM_8888, drawBuffer, BUFFER_WIDTH);
    sceGuDispBuffer(SCREEN_WIDTH, SCREEN_HEIGHT, displayBuffer, BUFFER_WIDTH);
    sceGuDepthBuffer(depthBuffer, BUFFER_WIDTH);

    sceGuOffset(2048 - SCREEN_WIDTH / 2, 2048 - SCREEN_HEIGHT / 2);
    sceGuViewport(2048, 2048, SCREEN_WIDTH, SCREEN_HEIGHT);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);

    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);

    sceGuFinish();
    sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);

    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);

    while (1) {
        SceCtrlData pad;
        sceCtrlReadBufferPositive(&pad, 1);

        if (pad.Buttons & PSP_CTRL_START) {
            break;
        }

        sceGuStart(GU_DIRECT, displayList);

        sceGuClearColor(0xFF45484B);
        sceGuClearDepth(0);
        sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();
        sceGumPerspective(45.0f, 16.0f / 9.0f, 0.5f, 100.0f);

        ScePspFVector3 camera = {0.0f, -7.0f, -14.0f};

        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();
        sceGumTranslate(&camera);

        sceGumMatrixMode(GU_MODEL);
        sceGumLoadIdentity();

        sceGumDrawArray(
            GU_TRIANGLES,
            GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
            6, 0, ground
        );

        sceGumDrawArray(
            GU_TRIANGLES,
            GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
            sizeof(buildings) / sizeof(Vertex), 0, buildings
        );

        sceGuFinish();
        sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);

        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuTerm();
    sceKernelExitGame();

    return 0;
}
