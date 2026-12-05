
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspgum.h>

PSP_MODULE_INFO("District 01", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUFFER_WIDTH 512
#define MAX_BUILDING_VERTICES 216

static unsigned int __attribute__((aligned(16))) displayList[262144];

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

typedef struct {
    float x, z, width, height, depth;
} Building;

static Vertex city[] = {
    {0xFF55585A,-20,-1,20},
    {0xFF55585A,20,-1,20},
    {0xFF55585A,20,-1,-20},
    {0xFF55585A,-20,-1,20},
    {0xFF55585A,20,-1,-20},
    {0xFF55585A,-20,-1,-20}
};

static Building buildingData[] = {
    {-5,3,4,5,4},
    {2,1,5,7,5},
    {-10,-5,5,8,5},
    {8,-7,6,6,5},
    {-3,-12,5,4,4},
    {5,12,5,9,5}
};

static Vertex buildings[MAX_BUILDING_VERTICES];
static int buildingVertexCount = 0;

static void addFace(
    float ax, float ay, float az,
    float bx, float by, float bz,
    float cx, float cy, float cz,
    float dx, float dy, float dz,
    unsigned int color
) {
    Vertex face[6] = {
        {color, ax, ay, az},
        {color, bx, by, bz},
        {color, cx, cy, cz},
        {color, ax, ay, az},
        {color, cx, cy, cz},
        {color, dx, dy, dz}
    };

    int i;

    for (i = 0; i < 6; i++) {
        buildings[buildingVertexCount++] = face[i];
    }
}

static void buildCityBuildings(void) {
    int i;

    for (i = 0; i < sizeof(buildingData) / sizeof(Building); i++) {
        Building b = buildingData[i];

        float x = b.x;
        float z = b.z;
        float w = b.width;
        float h = b.height;
        float d = b.depth;

        float bottom = -1.0f;

        addFace(
            x,bottom,z,
            x+w,bottom,z,
            x+w,h,z,
            x,h,z,
            0xFF77716A
        );

        addFace(
            x+w,bottom,z-d,
            x,bottom,z-d,
            x,h,z-d,
            x+w,h,z-d,
            0xFF514D49
        );

        addFace(
            x,bottom,z-d,
            x,bottom,z,
            x,h,z,
            x,h,z-d,
            0xFF68635C
        );

        addFace(
            x+w,bottom,z,
            x+w,bottom,z-d,
            x+w,h,z-d,
            x+w,h,z,
            0xFF918579
        );

        addFace(
            x,h,z,
            x+w,h,z,
            x+w,h,z-d,
            x,h,z-d,
            0xFFAAA092
        );

        addFace(
            x,bottom,z-d,
            x+w,bottom,z-d,
            x+w,bottom,z,
            x,bottom,z,
            0xFF45413C
        );
    }
}

int main(void) {
    void *drawBuffer = guGetStaticVramBuffer(
        BUFFER_WIDTH, SCREEN_HEIGHT, GU_PSM_8888
    );

    void *displayBuffer = guGetStaticVramBuffer(
        BUFFER_WIDTH, SCREEN_HEIGHT, GU_PSM_8888
    );

    void *depthBuffer = guGetStaticVramBuffer(
        BUFFER_WIDTH, SCREEN_HEIGHT, GU_PSM_4444
    );

    buildCityBuildings();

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

        sceGumDrawArray(
            GU_TRIANGLES,
            GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
            6, 0, city
        );

        sceGumDrawArray(
            GU_TRIANGLES,
            GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
            buildingVertexCount, 0, buildings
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
