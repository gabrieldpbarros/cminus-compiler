#ifndef GERADOR_CODIGO_INTERMEDIARIO
#define GERADOR_CODIGO_INTERMEDIARIO

#include <iosfwd>

struct No;

namespace gerador_codigo_intermediario {
    // Escreve as quadruplas de um programa que passou pela analise semantica.
    // FUN e END delimitam as funcoes. Os inicializadores globais ficam fora
    // desses blocos e sao executados na ordem de emissao, antes de main.
    // ALLOC registra a quantidade de elementos de um vetor; acessos usam bytes.
    void gerar(const No& programa, std::ostream& destino);
}

#endif
