// gartic_render.cpp - renderizador por software com fonte arredondada, cantos suaves e transparencia
#include "gartic_render.h"
#include "gartic_assets.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

// ---------------- fonte ----------------
static const int kScales[6] = { 1, 2, 3, 4, 5, 10 };
static int g_idx[6][256];
static bool g_idxReady = false;

static void BuildIndex() {
    for (int s = 0; s < 6; s++) for (int c = 0; c < 256; c++) g_idx[s][c] = -1;
    for (int i = 0; i < kGlyphCount; i++) {
        int sc = kGlyphTable[i * 8], code = kGlyphTable[i * 8 + 1];
        for (int s = 0; s < 6; s++) if (kScales[s] == sc && code < 256) g_idx[s][code] = i;
    }
    g_idxReady = true;
}
static int ScaleSlot(int scale) {
    int best = 0;
    for (int s = 0; s < 6; s++) if (kScales[s] <= scale) best = s;
    return best;
}
// le um caractere UTF-8 e devolve o codigo (>255 vira '?')
static int NextCode(const char*& p) {
    unsigned char c = (unsigned char)*p++;
    if (c < 0x80) return c;
    if ((c & 0xE0) == 0xC0 && *p) { int c2 = (unsigned char)*p++; int v = ((c & 0x1F) << 6) | (c2 & 0x3F); return v < 256 ? v : '?'; }
    if ((c & 0xF0) == 0xE0) { if (*p) p++; if (*p) p++; return '?'; }
    if ((c & 0xF8) == 0xF0) { for (int k = 0; k < 3 && *p; k++) p++; return '?'; }
    return c;   // Latin-1 solto
}
static int FindGlyph(int slot, int code) {
    int g = (code >= 0 && code < 256) ? g_idx[slot][code] : -1;
    if (g < 0 && code >= 'a' && code <= 'z') g = g_idx[slot][code - 32];   // escala 10 so tem maiusculas
    if (g < 0) g = g_idx[slot]['?'];
    return g;
}

// ---------------- base ----------------
GSoftRenderer::GSoftRenderer(int w, int h) : width(w), height(h) {
    pixels = new unsigned[w * h];
    memset(pixels, 0, sizeof(unsigned) * w * h);
    m_bg[0] = m_bg[1] = 0;
    if (!g_idxReady) BuildIndex();
}
GSoftRenderer::~GSoftRenderer() { delete[] pixels; delete[] m_bg[0]; delete[] m_bg[1]; }

void GSoftRenderer::Plot(int x, int y, unsigned argb, int cov) {
    if (x < 0 || y < 0 || x >= width || y >= height) return;
    unsigned a = (argb >> 24) * (unsigned)cov / 255;
    if (a == 0) return;
    unsigned* d = pixels + y * width + x;
    if (a >= 255) { *d = 0xFF000000u | (argb & 0xFFFFFF); return; }
    unsigned dst = *d, ia = 255 - a;
    unsigned r = (((argb >> 16) & 255) * a + ((dst >> 16) & 255) * ia) / 255;
    unsigned g = (((argb >> 8) & 255) * a + ((dst >> 8) & 255) * ia) / 255;
    unsigned b = ((argb & 255) * a + (dst & 255) * ia) / 255;
    *d = 0xFF000000u | (r << 16) | (g << 8) | b;
}

void GSoftRenderer::FillRect(int x, int y, int w, int h, unsigned argb) {
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
    int x1 = x + w > width ? width : x + w, y1 = y + h > height ? height : y + h;
    if ((argb >> 24) >= 255) {
        unsigned c = 0xFF000000u | (argb & 0xFFFFFF);
        for (int yy = y0; yy < y1; yy++) {
            unsigned* row = pixels + yy * width;
            for (int xx = x0; xx < x1; xx++) row[xx] = c;
        }
    } else {
        for (int yy = y0; yy < y1; yy++) for (int xx = x0; xx < x1; xx++) Plot(xx, yy, argb, 255);
    }
}

void GSoftRenderer::FillGradV(int x, int y, int w, int h, unsigned top, unsigned bottom) {
    for (int i = 0; i < h; i++) {
        int t = h > 1 ? i * 255 / (h - 1) : 0;
        unsigned a = (((top >> 24) * (255 - t) + (bottom >> 24) * t) / 255);
        unsigned r = ((((top >> 16) & 255) * (255 - t) + ((bottom >> 16) & 255) * t) / 255);
        unsigned g = ((((top >> 8) & 255) * (255 - t) + ((bottom >> 8) & 255) * t) / 255);
        unsigned b = (((top & 255) * (255 - t) + (bottom & 255) * t) / 255);
        FillRect(x, y + i, w, 1, (a << 24) | (r << 16) | (g << 8) | b);
    }
}

// ---------------- formas ----------------
void GSoftRenderer::FillRoundRect(int x, int y, int w, int h, int rad, unsigned argb) {
    if (w <= 0 || h <= 0) return;
    if (rad * 2 > w) rad = w / 2;
    if (rad * 2 > h) rad = h / 2;
    if (rad <= 0) { FillRect(x, y, w, h, argb); return; }
    FillRect(x, y + rad, w, h - 2 * rad, argb);                 // miolo
    for (int row = 0; row < rad; row++) {                       // faixas de cima e de baixo com cantos
        float dy = (float)(rad - row) - 0.5f;                   // distancia do centro do arco ate a linha
        float half = sqrtf((float)rad * rad - dy * dy);         // meia largura util da corda
        int inset = rad - (int)floorf(half + 0.5f);
        int rx0 = x + inset, rx1 = x + w - inset;
        if (rx1 > rx0) { FillRect(rx0, y + row, rx1 - rx0, 1, argb); FillRect(rx0, y + h - 1 - row, rx1 - rx0, 1, argb); }
        // pixels de borda suave
        for (int k = 0; k < 2; k++) {
            float cov = half - (float)(rad - inset) + 1.0f - (float)k;
            (void)cov;
        }
        int ex = x + inset - 1;
        float f = half + 0.5f - floorf(half + 0.5f);
        int c = (int)(f * 255);
        if (c > 0) {
            Plot(ex, y + row, argb, c);               Plot(x + w - inset, y + row, argb, c);
            Plot(ex, y + h - 1 - row, argb, c);       Plot(x + w - inset, y + h - 1 - row, argb, c);
        }
    }
}

void GSoftRenderer::Panel(int x, int y, int w, int h, int rad, int border, unsigned borderArgb, unsigned fillArgb) {
    FillRoundRect(x, y, w, h, rad, borderArgb);
    int in = rad - border; if (in < 0) in = 0;
    FillRoundRect(x + border, y + border, w - 2 * border, h - 2 * border, in, fillArgb);
}

void GSoftRenderer::FillCircle(int cx, int cy, int rad, unsigned argb) {
    for (int yy = -rad - 1; yy <= rad + 1; yy++)
        for (int xx = -rad - 1; xx <= rad + 1; xx++) {
            float d = sqrtf((float)(xx * xx + yy * yy));
            float cov = (float)rad + 0.5f - d;
            if (cov <= 0) continue;
            Plot(cx + xx, cy + yy, argb, cov >= 1.0f ? 255 : (int)(cov * 255));
        }
}

// ---------------- texto ----------------
int GSoftRenderer::TextWidth(const char* s, int scale) {
    int slot = ScaleSlot(scale), w = 0;
    while (*s) {
        int g = FindGlyph(slot, NextCode(s));
        if (g >= 0) w += kGlyphTable[g * 8 + 6];
    }
    return w;
}

void GSoftRenderer::Text(int x, int y, const char* s, unsigned argb, int scale) {
    int slot = ScaleSlot(scale);
    int cap = kCapTable[slot * 2 + 1];
    int base = y + cap;
    while (*s) {
        int g = FindGlyph(slot, NextCode(s));
        if (g < 0) continue;
        const int* t = kGlyphTable + g * 8;
        int w = t[2], h = t[3], gx = x + t[4], gy = base + t[5];
        const unsigned char* src = kFontBlob + t[7];
        for (int j = 0; j < h; j++) {
            int py = gy + j;
            if (py < 0 || py >= height) continue;
            for (int i = 0; i < w; i++) {
                int a = src[j * w + i];
                if (a) Plot(gx + i, py, argb, a);
            }
        }
        x += t[6];
    }
}

void GSoftRenderer::TextOutlined(int x, int y, const char* s, unsigned fill, unsigned outline, int scale, int thick) {
    static const int dx[8] = { -1, 0, 1, -1, 1, -1, 0, 1 }, dy[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };
    for (int t = thick; t >= 1; t--)
        for (int k = 0; k < 8; k++) Text(x + dx[k] * t, y + dy[k] * t, s, outline, scale);
    Text(x, y, s, fill, scale);
}

// ---------------- imagens ----------------
void GSoftRenderer::Blit(int x, int y, int w, int h, const unsigned* px, int scale) {
    for (int sy = 0; sy < h; sy++) {
        int dy = y + sy * scale;
        if (dy + scale <= 0 || dy >= height) continue;
        for (int sx = 0; sx < w; sx++) {
            int dx = x + sx * scale;
            if (dx + scale <= 0 || dx >= width) continue;
            FillRect(dx, dy, scale, scale, px[sy * w + sx]);
        }
    }
}

void GSoftRenderer::BlitArgb(int x, int y, int w, int h, const unsigned* px) {
    for (int j = 0; j < h; j++) {
        int py = y + j; if (py < 0 || py >= height) continue;
        for (int i = 0; i < w; i++) {
            unsigned c = px[j * w + i];
            if ((c >> 24) == 0) continue;
            Plot(x + i, py, c, 255);
        }
    }
}

void GSoftRenderer::DrawLogo(int x, int y) { BlitArgb(x, y, kLogoW, kLogoH, kLogo); }
void GSoftRenderer::DrawCrown(int x, int y, int w) {
    int h = w * kCrownH / kCrownW;
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            unsigned px = kCrown[(j * kCrownH / h) * kCrownW + i * kCrownW / w];
            if ((px >> 24) == 0) continue;
            Plot(x + i, y + j, px, 255);
        }
}
void GSoftRenderer::DrawIllustration(int x, int y) { BlitArgb(x, y, kIllW, kIllH, kIll); }

void GSoftRenderer::DrawIcon(int id, int x, int y, int size, unsigned argb) {
    if (id < 0 || id >= kIconCount || size <= 0) return;
    const unsigned char* src = kIcons + id * kIconSize * kIconSize;
    for (int j = 0; j < size; j++) {
        int sy = j * kIconSize / size;
        for (int i = 0; i < size; i++) {
            int a = src[sy * kIconSize + i * kIconSize / size];
            if (a) Plot(x + i, y + j, argb, a);
        }
    }
}

void GSoftRenderer::DrawBg(int light) {
    int k = light ? 1 : 0;
    if (!m_bg[k]) {   // amplia o fundo 640x360 para 1280x720 (bilinear) so na primeira vez
        const unsigned char* s = light ? kBg_light : kBg_dark;
        unsigned* d = new unsigned[1280 * 720];
        for (int y = 0; y < 720; y++) {
            int fy = (y * 256 - 128) / 2; int y0 = fy >> 8, wy = fy & 255;
            if (y0 < 0) { y0 = 0; wy = 0; } int y1 = y0 + 1 > 359 ? 359 : y0 + 1;
            for (int xx = 0; xx < 1280; xx++) {
                int fx = (xx * 256 - 128) / 2; int x0 = fx >> 8, wx = fx & 255;
                if (x0 < 0) { x0 = 0; wx = 0; } int x1 = x0 + 1 > 639 ? 639 : x0 + 1;
                unsigned c = 0;
                for (int ch = 0; ch < 3; ch++) {
                    int a = s[(y0 * 640 + x0) * 3 + ch], b = s[(y0 * 640 + x1) * 3 + ch];
                    int c2 = s[(y1 * 640 + x0) * 3 + ch], dd = s[(y1 * 640 + x1) * 3 + ch];
                    int top = a * (256 - wx) + b * wx, bot = c2 * (256 - wx) + dd * wx;
                    int v = (top * (256 - wy) + bot * wy) >> 16;
                    c = (c << 8) | (unsigned)v;
                }
                d[y * 1280 + xx] = 0xFF000000u | c;
            }
        }
        m_bg[k] = d;
    }
    if (width == 1280 && height == 720) memcpy(pixels, m_bg[k], sizeof(unsigned) * 1280 * 720);
}

bool GSoftRenderer::SavePPM(const char* path) const {
    FILE* f = fopen(path, "wb");
    if (!f) return false;
    fprintf(f, "P6\n%d %d\n255\n", width, height);
    for (int i = 0; i < width * height; i++) {
        unsigned c = pixels[i];
        unsigned char rgb[3] = { (unsigned char)(c >> 16), (unsigned char)(c >> 8), (unsigned char)c };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    return true;
}
