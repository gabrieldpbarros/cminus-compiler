#ifndef ANALISADOR_SEMANTICO
#define ANALISADOR_SEMANTICO

#include <iosfwd>

struct No;

namespace analisador_semantico {
    // Recebe a raiz da AST apos uma analise sintatica sem erros.
    // Escreve os erros em diagnosticos e retorna a quantidade encontrada.
    int analisar(const No& programa, std::ostream& diagnosticos);
}

#endif
