#ifndef GERADOR_CODIGO_INTERMEDIARIO
#define GERADOR_CODIGO_INTERMEDIARIO

#include <iosfwd>

struct No;

namespace gerador_codigo_intermediario {
    // Escreve as quadruplas de um programa que passou pela analise semantica.
    void gerar(const No& programa, std::ostream& destino);
}

#endif
