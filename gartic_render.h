// gartic_render.h - interface de desenho + renderizador por software (framebuffer 32 bits ARGB)
#pragma once

class GRenderer {
public:
    virtual ~GRenderer() {}
    virtual void FillRect(int x, int y, int w, int h, unsigned argb) = 0;     // aceita transparencia (alfa < 255)
    virtual void Text(int x, int y, const char* s, unsigned argb, int scale) = 0;   // fonte Fredoka; y = topo das maiusculas
    virtual int  TextWidth(const char* s, int scale) = 0;
    // copia uma imagem ARGB (w*h) ampliada por 'scale' (inteiro >= 1)
    virtual void Blit(int x, int y, int w, int h, const unsigned* px, int scale) = 0;

    // ---- visual novo ----
    virtual void FillRoundRect(int x, int y, int w, int h, int rad, unsigned argb) = 0;
    // retangulo arredondado com borda: desenha a borda por fora e o miolo por dentro
    virtual void Panel(int x, int y, int w, int h, int rad, int border, unsigned borderArgb, unsigned fillArgb) = 0;
    virtual void FillCircle(int cx, int cy, int rad, unsigned argb) = 0;
    virtual void FillGradV(int x, int y, int w, int h, unsigned top, unsigned bottom) = 0;
    virtual void DrawBg(int light) = 0;                       // fundo ilustrado (0 = azul escuro, 1 = claro)
    virtual void DrawLogo(int x, int y) = 0;
    virtual void DrawIcon(int id, int x, int y, int size, unsigned argb) = 0;
    virtual void DrawCrown(int x, int y, int w) = 0;
    virtual void DrawIllustration(int x, int y) = 0;
    virtual void TextOutlined(int x, int y, const char* s, unsigned fill, unsigned outline, int scale, int thick) = 0;
};

// Renderizador por software. No Xbox 360, copie 'pixels' para a tela no fim de cada frame.
class GSoftRenderer : public GRenderer {
public:
    GSoftRenderer(int w, int h);
    virtual ~GSoftRenderer();
    virtual void FillRect(int x, int y, int w, int h, unsigned argb);
    virtual void Text(int x, int y, const char* s, unsigned argb, int scale);
    virtual int  TextWidth(const char* s, int scale);
    virtual void Blit(int x, int y, int w, int h, const unsigned* px, int scale);
    virtual void FillRoundRect(int x, int y, int w, int h, int rad, unsigned argb);
    virtual void Panel(int x, int y, int w, int h, int rad, int border, unsigned borderArgb, unsigned fillArgb);
    virtual void FillCircle(int cx, int cy, int rad, unsigned argb);
    virtual void FillGradV(int x, int y, int w, int h, unsigned top, unsigned bottom);
    virtual void DrawBg(int light);
    virtual void DrawLogo(int x, int y);
    virtual void DrawIcon(int id, int x, int y, int size, unsigned argb);
    virtual void DrawCrown(int x, int y, int w);
    virtual void DrawIllustration(int x, int y);
    virtual void TextOutlined(int x, int y, const char* s, unsigned fill, unsigned outline, int scale, int thick);

    unsigned* pixels;   // largura*altura, linha a linha
    int width, height;
    bool SavePPM(const char* path) const;   // so para depuracao no PC

private:
    void Plot(int x, int y, unsigned argb, int cov);        // mistura um pixel (cov 0..255 multiplica o alfa)
    void BlitArgb(int x, int y, int w, int h, const unsigned* px);
    unsigned* m_bg[2];
};
