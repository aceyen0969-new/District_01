#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>

PSP_MODULE_INFO("AOT Homebrew", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUFFER_WIDTH 512

static unsigned int __attribute__((aligned(16))) displayList[262144];

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

static Vertex cube[] = {
    {0xFFFF4040, -1,-1, 1}, {0xFFFF4040, 1,-1, 1}, {0xFFFF4040, 1,1, 1},
    {0xFFFF4040, -1,-1, 1}, {0xFFFF4040, 1,1, 1}, {0xFFFF4040, -1,1, 1},

    {0xFF40FF40, 1,-1,-1}, {0xFF40FF40, -1,-1,-1}, {0xFF40FF40, -1,1,-1},
    {0xFF40FF40, 1,-1,-1}, {0xFF40FF40, -1,1,-1}, {0xFF40FF40, 1,1,-1},

    {0xFF4040FF, -1,-1,-1}, {0xFF4040FF, -1,-1,1}, {0xFF4040FF, -1,1,1},
    {0xFF4040FF, -1,-1,-1}, {0xFF4040FF, -1,1,1}, {0xFF4040FF, -1,1,-1},

    {0xFFFFFF40, 1,-1,1}, {0xFFFFFF40, 1,-1,-1}, {0xFFFFFF40, 1,1,-1},
    {0xFFFFFF40, 1,-1,1}, {0xFFFFFF40, 1,1,-1}, {0xFFFFFF40, 1,1,1},

    {0xFFFF40FF, -1,1,1}, {0xFFFF40FF, 1,1,1}, {0xFFFF40FF, 1,1,-1},
    {0xFFFF40FF, -1,1,1}, {0xFFFF40FF, 1,1,-1}, {0xFFFF40FF, -1,1,-1},

    {0xFF40FFFF, -1,-1,-1}, {0xFF40FFFF, 1,-1,-1}, {0xFF40FFFF, 1,-1,1},
    {0xFF40FFFF, -1,-1,-1}, {0xFF40FFFF, 1,-1,1}, {0xFF40FFFF, -1,-1,1}
};

int main(void) {
    void* drawBuffer = guGetStaticVramBuffer(
        BUFFER_WIDTH, SCREEN_HEIGHT, GU_PSM_8888
    );

    void* displayBuffer = guGetStaticVramBuffer(
        BUFFER_WIDTH, SCREEN_HEIGHT, GU_PSM_8888
    );

    void* depthBuffer = guGetStaticVramBuffer(
        BUFFER_WIDTH, SCREEN_HEIGHT, GU_PSM_4444
    );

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

    ScePspFVector3 camera = {0.0f, 0.0f, -5.0f};
    float angle = 0.0f;

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);

    while (1) {
        SceCtrlData pad;
        sceCtrlReadBufferPositive(&pad, 1);

        if (pad.Buttons & PSP_CTRL_START) {
            break;
        }

        sceGuStart(GU_DIRECT, displayList);

        sceGuClearColor(0xFF101018);
        sceGuClearDepth(0);
        sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();
        sceGumPerspective(45.0f, 16.0f / 9.0f, 0.5f, 100.0f);

        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();
        sceGumTranslate(&camera);

        sceGumMatrixMode(GU_MODEL);
        sceGumLoadIdentity();

        sceGumRotateX(angle);
        sceGumRotateY(angle * 0.8f);
        sceGumRotateZ(angle * 0.5f);

        sceGumDrawArray(
            GU_TRIANGLES,
            GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
            36,
            0,
            cube
        );

        sceGuFinish();
        sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);

        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();

        angle += 0.015f;
    }

    sceGuTerm();
    sceKernelExitGame();

    return 0;
}
