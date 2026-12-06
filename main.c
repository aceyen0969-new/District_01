#include "survivor.h"
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <math.h>

PSP_MODULE_INFO("District 01", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define SCREEN_WIDTH 480
#define SCREEN_HEIGHT 272
#define BUFFER_WIDTH 512
#define MAX_BUILDING_VERTICES 2048
#define MAX_SCENE_VERTICES 256
#define MAX_PLAYER_VERTICES 72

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

static Vertex streets[MAX_SCENE_VERTICES];
static int streetVertexCount = 0;

static Vertex player[MAX_PLAYER_VERTICES];
static int playerVertexCount = 0;

static float playerX = 0.0f;
static float playerZ = 0.0f;
static float playerRotation = 0.0f;

static void addFace(
    Vertex *target, int *count, int capacity,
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

    for (i = 0; i < 6 && *count < capacity; i++) {
        target[(*count)++] = face[i];
    }
}

static void addBuildingFace(
    float ax, float ay, float az,
    float bx, float by, float bz,
    float cx, float cy, float cz,
    float dx, float dy, float dz,
    unsigned int color
) {
    addFace(
        buildings, &buildingVertexCount, MAX_BUILDING_VERTICES,
        ax, ay, az, bx, by, bz, cx, cy, cz, dx, dy, dz, color
    );
}

static void addStreetFace(
    float ax, float ay, float az,
    float bx, float by, float bz,
    float cx, float cy, float cz,
    float dx, float dy, float dz,
    unsigned int color
) {
    addFace(
        streets, &streetVertexCount, MAX_SCENE_VERTICES,
        ax, ay, az, bx, by, bz, cx, cy, cz, dx, dy, dz, color
    );
}

static void addBox(
    Vertex *target, int *count, int capacity,
    float x, float y, float z,
    float w, float h, float d,
    unsigned int color
) {
    addFace(target,count,capacity,
        x,y,z, x+w,y,z, x+w,y+h,z, x,y+h,z,color);

    addFace(target,count,capacity,
        x+w,y,z-d, x,y,z-d, x,y+h,z-d, x+w,y+h,z-d,color);

    addFace(target,count,capacity,
        x,y,z-d, x,y,z, x,y+h,z, x,y+h,z-d,color);

    addFace(target,count,capacity,
        x+w,y,z, x+w,y,z-d, x+w,y+h,z-d, x+w,y+h,z,color);

    addFace(target,count,capacity,
        x,y+h,z, x+w,y+h,z, x+w,y+h,z-d, x,y+h,z-d,color);

    addFace(target,count,capacity,
        x,y,z-d, x+w,y,z-d, x+w,y,z, x,y,z,color);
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

            addBuildingFace(
                wx,windowBottom,front,
                wx+windowWidth,windowBottom,front,
                wx+windowWidth,windowBottom+windowHeight,front,
                wx,windowBottom+windowHeight,front,
                0xFFB5A58E
            );

            addBuildingFace(
                wx+0.09f,windowBottom+0.09f,front+0.04f,
                wx+windowWidth-0.09f,windowBottom+0.09f,front+0.04f,
                wx+windowWidth-0.09f,windowBottom+windowHeight-0.09f,front+0.04f,
                wx+0.09f,windowBottom+windowHeight-0.09f,front+0.04f,
                0xFF263D49
            );
        }
    }

    float doorX = b.x + (b.width - 1.0f) * 0.5f;

    addBuildingFace(
        doorX,bottom+0.05f,front,
        doorX+1.0f,bottom+0.05f,front,
        doorX+1.0f,bottom+1.6f,front,
        doorX,bottom+1.6f,front,
        0xFFB49A76
    );

    addBuildingFace(
        doorX+0.10f,bottom+0.10f,front+0.04f,
        doorX+0.90f,bottom+0.10f,front+0.04f,
        doorX+0.90f,bottom+1.50f,front+0.04f,
        doorX+0.10f,bottom+1.50f,front+0.04f,
        0xFF49372E
    );

    addBox(
        buildings,&buildingVertexCount,MAX_BUILDING_VERTICES,
        b.x + b.width * 0.35f,
        b.height,
        b.z - b.depth * 0.7f,
        1.2f,0.7f,1.2f,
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

        addBuildingFace(
            x,bottom,z, x+w,bottom,z, x+w,h,z, x,h,z,
            0xFF77716A
        );

        addBuildingFace(
            x+w,bottom,z-d, x,bottom,z-d, x,h,z-d, x+w,h,z-d,
            0xFF514D49
        );

        addBuildingFace(
            x,bottom,z-d, x,bottom,z, x,h,z, x,h,z-d,
            0xFF68635C
        );

        addBuildingFace(
            x+w,bottom,z, x+w,bottom,z-d, x+w,h,z-d, x+w,h,z,
            0xFF918579
        );

        addBuildingFace(
            x,h,z, x+w,h,z, x+w,h,z-d, x,h,z-d,
            0xFFAAA092
        );

        addBuildingFace(
            x,bottom,z-d, x+w,bottom,z-d, x+w,bottom,z, x,bottom,z,
            0xFF45413C
        );

        addBuildingDetails(b);
    }
}

static void buildStreets(void) {
    float roadY = -0.96f;

    addStreetFace(
        -4.0f,roadY,20, 4.0f,roadY,20,
        4.0f,roadY,-20, -4.0f,roadY,-20,
        0xFF292B2E
    );

    addStreetFace(
        -7.0f,-0.93f,20, -4.0f,-0.93f,20,
        -4.0f,-0.93f,-20, -7.0f,-0.93f,-20,
        0xFFAAA49A
    );

    addStreetFace(
        4.0f,-0.93f,20, 7.0f,-0.93f,20,
        7.0f,-0.93f,-20, 4.0f,-0.93f,-20,
        0xFFAAA49A
    );

    int i;

    for (i = 0; i < 10; i++) {
        float z = 16.0f - i * 4.0f;

        addStreetFace(
            -0.12f,-0.92f,z, 0.12f,-0.92f,z,
            0.12f,-0.92f,z-1.8f, -0.12f,-0.92f,z-1.8f,
            0xFFD6C9A8
        );
    }

    for (i = 0; i < 5; i++) {
        float x = -3.0f + i * 1.5f;

        addStreetFace(
            x,-0.91f,2.0f, x+0.65f,-0.91f,2.0f,
            x+0.65f,-0.91f,0.8f, x,-0.91f,0.8f,
            0xFFE1D8C4
        );
    }
}

static void buildPlayer(void) {
    addBox(
        player,&playerVertexCount,MAX_PLAYER_VERTICES,
        -0.22f,-0.65f,0.18f,
        0.44f,0.65f,0.36f,
        0xFF526D82
    );

    addBox(
        player,&playerVertexCount,MAX_PLAYER_VERTICES,
        -0.17f,0.0f,0.10f,
        0.34f,0.38f,0.30f,
        0xFFC5A17E
    );

    addBox(
        player,&playerVertexCount,MAX_PLAYER_VERTICES,
        -0.34f,-0.65f,0.12f,
        0.15f,0.55f,0.20f,
        0xFF30343B
    );

    addBox(
        player,&playerVertexCount,MAX_PLAYER_VERTICES,
        0.19f,-0.65f,0.12f,
        0.15f,0.55f,0.20f,
        0xFF30343B
    );

    addBox(
        player,&playerVertexCount,MAX_PLAYER_VERTICES,
        -0.32f,-0.12f,0.12f,
        0.12f,0.48f,0.20f,
        0xFF526D82
    );

    addBox(
        player,&playerVertexCount,MAX_PLAYER_VERTICES,
        0.20f,-0.12f,0.12f,
        0.12f,0.48f,0.20f,
        0xFF526D82
    );
}

static void updatePlayer(void) {
    SceCtrlData pad;
    sceCtrlReadBufferPositive(&pad, 1);

    float moveX = 0.0f;
    float moveZ = 0.0f;

    if (pad.Buttons & PSP_CTRL_START) {
        sceKernelExitGame();
    }

    if (pad.Lx < 112) moveX = (pad.Lx - 128) / 128.0f;
    if (pad.Lx > 144) moveX = (pad.Lx - 128) / 128.0f;

    if (pad.Ly < 112) moveZ = (pad.Ly - 128) / 128.0f;
    if (pad.Ly > 144) moveZ = (pad.Ly - 128) / 128.0f;

    float length = sqrtf(moveX * moveX + moveZ * moveZ);

    if (length > 1.0f) {
        moveX /= length;
        moveZ /= length;
    }

    float speed = 0.12f;

    playerX += moveX * speed;
    playerZ += moveZ * speed;

    if (playerX < -3.5f) playerX = -3.5f;
    if (playerX > 3.5f) playerX = 3.5f;

    if (playerZ < -18.0f) playerZ = -18.0f;
    if (playerZ > 18.0f) playerZ = 18.0f;

    if (length > 0.15f) {
        playerRotation = atan2f(moveX, -moveZ) * 57.29578f;
    }

    setSurvivorMoving(length > 0.15f);
}

int main(void) {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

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
    buildStreets();

    int survivorLoaded = loadSurvivor(
        "ms0:/PSP/GAME/AOT-Homebrew/District_01_Survivor.d01"
    );

    int animationLoaded = 0;

    if (survivorLoaded) {
        animationLoaded = loadSurvivorAnimation(
            "ms0:/PSP/GAME/AOT-Homebrew/District_01_Survivor_Animation.d01a"
        );
    }

    if (!survivorLoaded) {
        buildPlayer();
    }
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
        updatePlayer();
        updateSurvivorAnimation();

        sceGuStart(GU_DIRECT, displayList);

        sceGuClearColor(0xFF45484B);
        sceGuClearDepth(0);
        sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();
        sceGumPerspective(45.0f, 16.0f / 9.0f, 0.5f, 100.0f);

        ScePspFVector3 camera = {
            -playerX,
            -7.0f,
            -22.0f - playerZ
        };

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
            streetVertexCount, 0, streets
        );

        sceGumDrawArray(
            GU_TRIANGLES,
            GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
            buildingVertexCount, 0, buildings
        );

        sceGumPushMatrix();
        ScePspFVector3 playerPosition = {
            playerX, -1.0f, playerZ
        };

        sceGumTranslate(&playerPosition);
        sceGumRotateY(playerRotation * 0.01745329f);

        if (survivorLoaded) {
            drawSurvivor();
        } else {
        sceGumDrawArray(
            GU_TRIANGLES,
            GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
            playerVertexCount, 0, player
            );
    }

        sceGumPopMatrix();

        sceGuFinish();
        sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuTerm();
    sceKernelExitGame();

    return 0;
}
