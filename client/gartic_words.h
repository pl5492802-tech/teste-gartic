// gartic_words.h - palavras por tema/idioma (sem acentos). C++03.
#pragma once
// Devolve uma palavra sorteada. theme "todos" (ou vazio) mistura todos os temas. r = numero aleatorio.
const char* GarticWordRandom(const char* lang, const char* theme, unsigned r);
