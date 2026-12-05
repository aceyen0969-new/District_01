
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

static unsigned int __attribute__((aligned(16))) displayList[262144];
static unsigned int __attribute__((aligned(16))) stoneTexture[16 * 16];

typedef struct {
    float u, v;
    float x, y, z;
} TextureVertex;

typedef struct {
    float x, y, z;
} PositionVertex;

static const unsigned char boxIndices[36] = {
    4,5,6, 4,6,7,
    1,0,3, 1,3,2,
    0,4,7, 0,7,3,
    5,1,2, 5,2,6,
    3,7,6, 3,6,2,
    0,1,5, 0,5,4
};

static float playerX = 0.0f;
static float playerZ = 0.0f;
static float playerYaw = 0.0f;

static int cameraMode = 0;
static float manualYaw = 0.0f;
static float manualPitch = 0.22f;
static int hybridTimer = 0;

static void createStoneTexture(void) {
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            int noise = (x * 17 + y * 31 + x * y * 7) % 23;
            int mortar = (x % 4 == 0 || y % 4 == 0);
            int shade = mortar ? 55 : 88 + noise;

            stoneTexture[y * 16 + x] =
                0xFF000000 |
                (shade << 16) |
                (shade << 8) |
                shade;
        }
    }

    sceKernelDcacheWritebackAll();
}

static void drawGround(void) {
    TextureVertex *v = sceGuGetMemory(sizeof(TextureVertex) * 6);

    v[0] = (TextureVertex){0, 0, -13, 0, -13};
    v[1] = (TextureVertex){20, 0, 13, 0, -13};
    v[2] = (TextureVertex){20, 20, 13, 0, 13};

    v[3] = (TextureVertex){0, 0, -13, 0, -13};
    v[4] = (TextureVertex){20, 20, 13, 0, 13};
    v[5] = (TextureVertex){0, 20, -13, 0, 13};

    sceGuEnable(GU_TEXTURE_2D);
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexImage(0, 16, 16, 16, stoneTexture);
    sceGuTexWrap(GU_REPEAT, GU_REPEAT);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuColor(0xFFFFFFFF);

    sceGuDrawArray(
        GU_TRIANGLES,
        GU_TEXTURE_32BITF | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        6, 0, v
    );

    sceGuDisable(GU_TEXTURE_2D);
}

static void drawBox(
    float x0, float y0, float z0,
    float x1, float y1, float z1,
    unsigned int color
) {
    float p[8][3] = {
        {x0,y0,z0}, {x1,y0,z0},
        {x1,y1,z0}, {x0,y1,z0},
        {x0,y0,z1}, {x1,y0,z1},
        {x1,y1,z1}, {x0,y1,z1}
    };

    PositionVertex *v = sceGuGetMemory(sizeof(PositionVertex) * 36);

    for (int i = 0; i < 36; i++) {
        int index = boxIndices[i];

        v[i].x = p[index][0];
        v[i].y = p[index][1];
        v[i].z = p[index][2];
    }

    sceGuDisable(GU_TEXTURE_2D);
    sceGuColor(color);

    sceGuDrawArray(
        GU_TRIANGLES,
        GU_VERTEX_32BITF | GU_TRANSFORM_3D,
        36, 0, v
    );
}

static void drawEnvironment(void) {
    drawGround();

    drawBox(-12, 0, -12, 12, 7, -11.5f, 0xFF77716A);
    drawBox(-12, 0, 11.5f, 12, 7, 12, 0xFF77716A);
    drawBox(-12, 0, -12, -11.5f, 7, 12, 0xFF69645E);
    drawBox(11.5f, 0, -12, 12, 7, 12, 0xFF69645E);

    drawBox(-12, 6.5f, -12, 12, 7, 12, 0xFF514D49);

    drawBox(-8, 0, -2, -4, 3.2f, 2, 0xFF888075);
    drawBox(-8.3f, 3.2f, -2.3f, -3.7f, 3.6f, 2.3f, 0xFF514A43);
    drawBox(-6.7f, 0, -2.1f, -5.3f, 2.1f, -1.9f, 0xFF39332E);

    drawBox(4, 0, 2, 8, 4, 7, 0xFF81776D);
    drawBox(3.7f, 4, 1.7f, 8.3f, 4.4f, 7.3f, 0xFF514A43);
    drawBox(5.2f, 0, 1.9f, 6.8f, 2.2f, 2.1f, 0xFF39332E);

    drawBox(-7, 0, 7, -3, 2.8f, 10, 0xFF77736B);
    drawBox(-7.3f, 2.8f, 6.7f, -2.7f, 3.2f, 10.3f, 0xFF4C4945);

    drawBox(-2, 0, -8, 1, 2.5f, -5, 0xFF716B63);
    drawBox(-2.2f, 2.5f, -8.2f, 1.2f, 2.9f, -4.8f, 0xFF49433D);
}

static void drawPlayer(void) {
    sceGumPushMatrix();

    ScePspFVector3 position = {
        playerX, 0.0f, playerZ
    };

    sceGumTranslate(&position);
    sceGumRotateY(playerYaw);

    drawBox(-0.35f, 0.65f, -0.25f,
             0.35f, 1.35f, 0.25f,
             0xFF444C68);

    drawBox(-0.23f, 1.35f, -0.23f,
             0.23f, 1.78f, 0.23f,
             0xFFB58E70);

    drawBox(-0.32f, 0.05f, -0.2f,
            -0.05f, 0.65f, 0.2f,
             0xFF373A43);

    drawBox(0.05f, 0.05f, -0.2f,
            0.32f, 0.65f, 0.2f,
             0xFF373A43);

    sceGumPopMatrix();
}

static void updateCamera(SceCtrlData *pad) {
    int left = pad->Buttons & PSP_CTRL_LEFT;
    int right = pad->Buttons & PSP_CTRL_RIGHT;
    int up = pad->Buttons & PSP_CTRL_UP;
    int down = pad->Buttons & PSP_CTRL_DOWN;

    int cameraInput = left || right || up || down;

    if (cameraMode == 0) {
        manualYaw = playerYaw;
        manualPitch = 0.22f;
    }

    if (cameraMode == 1) {
        if (left) manualYaw -= 0.035f;
        if (right) manualYaw += 0.035f;
        if (up) manualPitch += 0.02f;
        if (down) manualPitch -= 0.02f;
    }

    if (cameraMode == 2) {
        if (cameraInput) {
            hybridTimer = 90;

            if (left) manualYaw -= 0.035f;
            if (right) manualYaw += 0.035f;
            if (up) manualPitch += 0.02f;
            if (down) manualPitch -= 0.02f;
        } else if (hybridTimer > 0) {
            hybridTimer--;
        } else {
            manualYaw += (playerYaw - manualYaw) * 0.04f;
            manualPitch += (0.22f - manualPitch) * 0.04f;
        }
    }

    if (manualPitch < -0.15f) manualPitch = -0.15f;
    if (manualPitch > 0.85f) manualPitch = 0.85f;
}

int main(void) {
    createStoneTexture();

    void *drawBuffer = guGetStaticVramBuffer(
        BUFFER_WIDTH, SCREEN_HEIGHT, GU_PSM_8888
    );

    void *displayBuffer = guGetStaticVramBuffer(
        BUFFER_WIDTH, SCREEN_HEIGHT, GU_PSM_8888
    );

    void *depthBuffer = guGetStaticVramBuffer(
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

    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    unsigned int oldButtons = 0;

    while (1) {
        SceCtrlData pad;
        sceCtrlReadBufferPositive(&pad, 1);

        if ((pad.Buttons & PSP_CTRL_START) &&
            !(oldButtons & PSP_CTRL_START)) {
            break;
        }

        if ((pad.Buttons & PSP_CTRL_SELECT) &&
            !(oldButtons & PSP_CTRL_SELECT)) {
            cameraMode = (cameraMode + 1) % 3;
            manualYaw = playerYaw;
            hybridTimer = 0;
        }

        float stickX = (pad.Lx - 128) / 128.0f;
        float stickY = (128 - pad.Ly) / 128.0f;

        if (fabsf(stickX) < 0.18f) stickX = 0.0f;
        if (fabsf(stickY) < 0.18f) stickY = 0.0f;

        float moveX =
            sinf(playerYaw) * stickY +
            cosf(playerYaw) * stickX;

        float moveZ =
            cosf(playerYaw) * stickY -
            sinf(playerYaw) * stickX;

        float length = sqrtf(moveX * moveX + moveZ * moveZ);

        if (length > 1.0f) {
            moveX /= length;
            moveZ /= length;
        }

        playerX += moveX * 0.075f;
        playerZ += moveZ * 0.075f;

        if (moveX != 0.0f || moveZ != 0.0f) {
            playerYaw = atan2f(moveX, moveZ);
        }

        if (playerX < -10.0f) playerX = -10.0f;
        if (playerX > 10.0f) playerX = 10.0f;
        if (playerZ < -10.0f) playerZ = -10.0f;
        if (playerZ > 10.0f) playerZ = 10.0f;

        updateCamera(&pad);

        float cameraYaw = manualYaw;
        float cameraPitch = manualPitch;

        float distance = 8.0f;

        ScePspFVector3 eye = {
            playerX - sinf(cameraYaw) * cosf(cameraPitch) * distance,
            1.8f + sinf(cameraPitch) * distance,
            playerZ - cosf(cameraYaw) * cosf(cameraPitch) * distance
        };

        ScePspFVector3 target = {
            playerX, 1.0f, playerZ
        };

        ScePspFVector3 upVector = {
            0.0f, 1.0f, 0.0f
        };

        sceGuStart(GU_DIRECT, displayList);

        sceGuClearColor(0xFF45484B);
        sceGuClearDepth(0);
        sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

        sceGumMatrixMode(GU_PROJECTION);
        sceGumLoadIdentity();
        sceGumPerspective(55.0f, 16.0f / 9.0f, 0.5f, 100.0f);

        sceGumMatrixMode(GU_VIEW);
        sceGumLoadIdentity();
        sceGumLookAt(&eye, &target, &upVector);

        sceGumMatrixMode(GU_MODEL);
        sceGumLoadIdentity();

        drawEnvironment();
        drawPlayer();

        sceGuFinish();
        sceGuSync(GU_SYNC_FINISH, GU_SYNC_WHAT_DONE);

        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();

        oldButtons = pad.Buttons;
    }

    sceGuTerm();
    sceKernelExitGame();

    return 0;
}
