
#include <pspkernel.h>
#include <pspdisplay.h>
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

static Vertex city[] = {
    {0xFF55585A,-20,-1,20},{0xFF55585A,20,-1,20},{0xFF55585A,20,-1,-20},
    {0xFF55585A,-20,-1,20},{0xFF55585A,20,-1,-20},{0xFF55585A,-20,-1,-20}
};

#define FACE(a,b,c,d,color) \
    {color,a[0],a[1],a[2]},{color,b[0],b[1],b[2]},{color,c[0],c[1],c[2]}, \
    {color,a[0],a[1],a[2]},{color,c[0],c[1],c[2]},{color,d[0],d[1],d[2]}

#define BUILDING(x,z,w,h,d) \
    { \
        FACE((float[3]){x,-1,z},(float[3]){x+w,-1,z},(float[3]){x+w,h,z},(float[3]){x,h,z},0xFF77716A), \
        FACE((float[3]){x+w,-1,z-d},(float[3]){x,-1,z-d},(float[3]){x,h,z-d},(float[3]){x+w,h,z-d},0xFF514D49), \
        FACE((float[3]){x,-1,z-d},(float[3]){x,-1,z},(float[3]){x,h,z},(float[3]){x,h,z-d},0xFF68635C), \
        FACE((float[3]){x+w,-1,z},(float[3]){x+w,-1,z-d},(float[3]){x+w,h,z-d},(float[3]){x+w,h,z},0xFF918579), \
        FACE((float[3]){x,h,z},(float[3]){x+w,h,z},(float[3]){x+w,h,z-d},(float[3]){x,h,z-d},0xFFAAA092), \
        FACE((float[3]){x,-1,z-d},(float[3]){x+w,-1,z-d},(float[3]){x+w,-1,z},(float[3]){x,-1,z},0xFF45413C) \
    }

static Vertex buildings[] = {
    BUILDING(-5,3,4,5,4),
    BUILDING(2,1,5,7,5),
    BUILDING(-10,-5,5,8,5),
    BUILDING(8,-7,6,6,5),
    BUILDING(-3,-12,5,4,4),
    BUILDING(5,12,5,9,5)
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

    while (1) {
        sceGuStart(GU_DIRECT, displayList);

        sceGuClearColor(0xFF45484B);
        sceGuClearDepth(0);
        sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();
        sceGumPerspective(45.0f, 16.0f / 9.0f, 0.5f, 100.0f);

        ScePspFVector3 camera = {0.0f, -7.0f, -22.0f};
        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();
        sceGumTranslate(&camera);

        sceGumMatrixMode(GU_MODEL);
        sceGumLoadIdentity();

        sceGumDrawArray(GU_TRIANGLES,
            GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
            6, 0, city);

        sceGumDrawArray(GU_TRIANGLES,
            GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
            sizeof(buildings) / sizeof(Vertex), 0, buildings);

        sceGuFinish();
        sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
