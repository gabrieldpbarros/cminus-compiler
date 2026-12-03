#ifndef ANALISADOR_SINTATICO
#define ANALISADOR_SINTATICO

#include "ast.hpp"
#include "tokens.hpp"
#include <vector>

namespace analisador_sintatico {
    // Recebe TODOS os tokens do programa (o ultimo deve ser NomeToken::END),
    // devolve a AST e informa quantos erros sintaticos foram encontrados.
    // Se total_erros > 0, a arvore pode estar incompleta e nao deve ir para o analisador semantico.
    NoPtr analisar(const std::vector<Token>& tokens, int& total_erros);
}

#endif