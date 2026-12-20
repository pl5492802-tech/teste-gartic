// gartic_assets.h - recursos visuais embutidos (gerados a partir dos modelos de tela)
#pragma once

// fonte arredondada: 8 inteiros por glifo = escala, codigo, w, h, xoff, yoff(rel. linha de base), avanco, offset no blob
extern const unsigned char kFontBlob[];
extern const int kGlyphCount;
extern const int kGlyphTable[];
extern const int kCapTable[];        // pares: escala, altura da letra maiuscula

extern const unsigned char kBg_dark[];    // 640x360 RGB (ampliado 2x na hora)
extern const unsigned char kBg_light[];

extern const int kLogoW, kLogoH;
extern const unsigned int kLogo[];        // ARGB
extern const int kIconSize, kIconCount;
extern const unsigned char kIcons[];      // alpha 8 bits, kIconCount imagens de kIconSize x kIconSize
extern const int kCrownW, kCrownH;
extern const unsigned int kCrown[];
extern const int kIllW, kIllH;
extern const unsigned int kIll[];

enum { ICON_PLAY, ICON_PEOPLE, ICON_PLUS, ICON_ENTER, ICON_WIFI, ICON_PEOPLE_H, ICON_CHAT_H, ICON_SEND, ICON_GEAR };
