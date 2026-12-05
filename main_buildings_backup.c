
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspgum.h>

PSP_MODULE_INFO("District 01", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUFFER_WIDTH 512
#define MAX_BUILDING_VERTICES 4096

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
        if (buildingVertexCount < MAX_BUILDING_VERTICES) {
            buildings[buildingVertexCount++] = face[i];
        }
    }
}

static void addBox(
    float x, float y, float z,
    float w, float h, float d,
    unsigned int color
) {
    addFace(
        x,y,z,
        x+w,y,z,
        x+w,y+h,z,
        x,y+h,z,
        color
    );

    addFace(
        x+w,y,z-d,
        x,y,z-d,
        x,y+h,z-d,
        x+w,y+h,z-d,
        color
    );

    addFace(
        x,y,z-d,
        x,y,z,
        x,y+h,z,
        x,y+h,z-d,
        color
    );

    addFace(
        x+w,y,z,
        x+w,y,z-d,
        x+w,y+h,z-d,
        x+w,y+h,z,
        color
    );

    addFace(
        x,y+h,z,
        x+w,y+h,z,
        x+w,y+h,z-d,
        x,y+h,z-d,
        color
    );

    addFace(
        x,y,z-d,
        x+w,y,z-d,
        x+w,y,z,
        x,y,z,
        color
    );
}

static void addBuildingDetails(Building b) {
    float bottom = -1.0f;
    float front = b.z + 0.05f;
    float windowWidth = 0.65f;
    float windowHeight = 0.85f;
    float positions[2];

    positions[0] = b.x + 0.55f;
    positions[1] = b.x + b.width - 1.20f;

    int row;
    int column;

    for (row = 0; bottom + 1.7f + row * 1.5f < b.height - 0.8f; row++) {
        float windowBottom = bottom + 1.7f + row * 1.5f;

        for (column = 0; column < 2; column++) {
            float wx = positions[column];

            addFace(
                wx,windowBottom,front,
                wx+windowWidth,windowBottom,front,
                wx+windowWidth,windowBottom+windowHeight,front,
                wx,windowBottom+windowHeight,front,
                0xFFB5A58E
            );

            addFace(
                wx+0.09f,windowBottom+0.09f,front+0.04f,
                wx+windowWidth-0.09f,windowBottom+0.09f,front+0.04f,
                wx+windowWidth-0.09f,windowBottom+windowHeight-0.09f,front+0.04f,
                wx+0.09f,windowBottom+windowHeight-0.09f,front+0.04f,
                0xFF263D49
            );
        }
    }

    float doorX = b.x + (b.width - 1.0f) * 0.5f;

    addFace(
        doorX,bottom+0.05f,front,
        doorX+1.0f,bottom+0.05f,front,
        doorX+1.0f,bottom+1.6f,front,
        doorX,bottom+1.6f,front,
        0xFFB49A76
    );

    addFace(
        doorX+0.10f,bottom+0.10f,front+0.04f,
        doorX+0.90f,bottom+0.10f,front+0.04f,
        doorX+0.90f,bottom+1.50f,front+0.04f,
        doorX+0.10f,bottom+1.50f,front+0.04f,
        0xFF49372E
    );

    addBox(
        b.x + b.width * 0.35f,
        b.height,
        b.z - b.depth * 0.7f,
        1.2f,
        0.7f,
        1.2f,
        0xFF77736D
    );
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

        addBuildingDetails(b);
    }
}

static void addGroundQuad(
    float x1, float z1,
    float x2, float z2,
    float y,
    unsigned int color
) {
    addFace(
        x1,y,z1,
        x2,y,z1,
        x2,y,z2,
        x1,y,z2,
        color
    );
}

static void buildCityStreets(void) {
    int i;

    float roadY = -0.94f;
    float markingY = -0.88f;

    addGroundQuad(
        -20,13.5f,
        20,18.5f,
        roadY,
        0xFF292D31
    );

    addGroundQuad(
        -20,12.2f,
        20,13.5f,
        roadY,
        0xFF777A78
    );

    addGroundQuad(
        -20,18.5f,
        20,19.8f,
        roadY,
        0xFF777A78
    );

    addGroundQuad(
        -20,12.0f,
        20,12.2f,
        markingY,
        0xFFB5AD9E
    );

    addGroundQuad(
        -20,19.8f,
        20,20.0f,
        markingY,
        0xFFB5AD9E
    );

    addGroundQuad(
        12.5f,-20,
        17.5f,20,
        roadY,
        0xFF292D31
    );

    addGroundQuad(
        11.2f,-20,
        12.5f,20,
        roadY,
        0xFF777A78
    );

    addGroundQuad(
        17.5f,-20,
        18.8f,20,
        roadY,
        0xFF777A78
    );

    addGroundQuad(
        11.0f,-20,
        11.2f,20,
        markingY,
        0xFFB5AD9E
    );

    addGroundQuad(
        18.8f,-20,
        19.0f,20,
        markingY,
        0xFFB5AD9E
    );

    for (i = 0; i < 8; i++) {
        float x = -18.0f + i * 3.7f;

        if (x > 10.0f) {
            continue;
        }

        addGroundQuad(
            x,15.92f,
            x+1.8f,16.08f,
            markingY,
            0xFFBDB9A9
        );
    }

    for (i = 0; i < 5; i++) {
        float z = -18.0f + i * 3.8f;

        addGroundQuad(
            14.92f,z,
            15.08f,z+1.8f,
            markingY,
            0xFFBDB9A9
        );
    }

    for (i = 0; i < 6; i++) {
        float x = 11.5f + i * 0.85f;

        addGroundQuad(
            x,13.7f,
            x+0.35f,18.3f,
            markingY,
            0xFFD0C9B7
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
    buildCityStreets();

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
