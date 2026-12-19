// main.cpp - ponte entre o Gartic 360 e o xsdk (video 1280x720 por software + controle)
#include <stdint.h>
#include <string.h>

#include "xsdk/gpu.h"
#include "xsdk/kernel.h"
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/splash.h"
#include "xsdk/texture.h"

#include "gartic_app.h"
#include "gartic_render.h"

static const int W = 1280, H = 720;
static GarticApp g_app;
static uint32_t g_swap[1280 * 720];   // pixels convertidos para a ordem da tela

static float Stick(int16_t v) {
    float f = (float)v / 32767.0f;
    if (f > -0.20f && f < 0.20f) return 0.0f;     // zona morta
    return f > 1.0f ? 1.0f : (f < -1.0f ? -1.0f : f);
}

static void ReadInput(GInput& in) {
    INPUT_STATE st; memset(&st, 0, sizeof(st));
    if (XamInputGetState(0, 0, &st) != 0) return;   // sem controle: tudo solto
    unsigned b = st.gamepad.buttons;
    in.up = (b & INPUT_GAMEPAD_DPAD_UP) != 0;       in.down = (b & INPUT_GAMEPAD_DPAD_DOWN) != 0;
    in.left = (b & INPUT_GAMEPAD_DPAD_LEFT) != 0;   in.right = (b & INPUT_GAMEPAD_DPAD_RIGHT) != 0;
    in.a = (b & INPUT_GAMEPAD_A) != 0;  in.b = (b & INPUT_GAMEPAD_B) != 0;
    in.x = (b & INPUT_GAMEPAD_X) != 0;  in.y = (b & INPUT_GAMEPAD_Y) != 0;
    in.lb = (b & INPUT_GAMEPAD_LEFT_SHOULDER) != 0;  in.rb = (b & INPUT_GAMEPAD_RIGHT_SHOULDER) != 0;
    in.start = (b & INPUT_GAMEPAD_START) != 0;       in.back = (b & INPUT_GAMEPAD_BACK) != 0;
    in.lx = Stick(st.gamepad.thumb_lx);
    in.ly = Stick(st.gamepad.thumb_ly);             // positivo = para cima
    in.lt = st.gamepad.left_trigger / 255.0f;
    in.rt = st.gamepad.right_trigger / 255.0f;
}

int main(void) {
    xsdk_log_write("gartic360: iniciando");
    xsdk_splash_show(1500);
    NTSTATUS s = xsdk_gpu_open();
    if (!NT_SUCCESS(s)) { xsdk_log_write("gartic360: xsdk_gpu_open falhou 0x%08X", (unsigned)s); return 1; }
    uint32_t w = 0, h = 0;
    s = xsdk_present_open(XSDK_DISPLAY_720P, 2, 1, &w, &h);
    if (!NT_SUCCESS(s)) { xsdk_log_write("gartic360: xsdk_present_open falhou 0x%08X", (unsigned)s); return 1; }
    xsdk_log_write("gartic360: tela %ux%u", (unsigned)w, (unsigned)h);

    GSoftRenderer fb(W, H);
    XsdkTexture tex;
    xsdk_texture_init(&tex, XSDK_FORMAT_A8R8G8B8, W, H, 1, true);

    for (;;) {
        GInput in;
        ReadInput(in);
        g_app.Update(in);
        g_app.Render(fb);

        uint32_t addr;
        if (!NT_SUCCESS(xsdk_present_begin(&addr, 5000))) break;
        for (int i = 0; i < W * H; i++) g_swap[i] = __builtin_bswap32(fb.pixels[i]);
        xsdk_texture_attach(&tex, xsdk_present_pixels(addr));
        xsdk_texture_upload(&tex, 0, g_swap, W * 4);
        xsdk_present_end();
    }
    xsdk_present_close();
    xsdk_gpu_close();
    return 0;
}
