// gartic_render.h - interface de desenho + renderizador por software (framebuffer 32 bits ARGB)
#pragma once

class GRenderer {
public:
    virtual ~GRenderer() {}
    virtual void FillRect(int x, int y, int w, int h, unsigned argb) = 0;
    virtual void Text(int x, int y, const char* s, unsigned argb, int scale) = 0;   // fonte 5x7
    virtual int  TextWidth(const char* s, int scale) = 0;
    // copia uma imagem ARGB (w*h) ampliada por 'scale' (inteiro >= 1)
    virtual void Blit(int x, int y, int w, int h, const unsigned* px, int scale) = 0;
};

// Renderizador por software. No Xbox 360, copie 'pixels' para a textura/tela no fim de cada frame
// (do mesmo jeito que seus outros jogos com software renderer fazem).
class GSoftRenderer : public GRenderer {
public:
    GSoftRenderer(int w, int h);
    virtual ~GSoftRenderer();
    virtual void FillRect(int x, int y, int w, int h, unsigned argb);
    virtual void Text(int x, int y, const char* s, unsigned argb, int scale);
    virtual int  TextWidth(const char* s, int scale);
    virtual void Blit(int x, int y, int w, int h, const unsigned* px, int scale);

    unsigned* pixels;   // largura*altura, linha a linha
    int width, height;
    bool SavePPM(const char* path) const;   // so para depuracao no PC
};
