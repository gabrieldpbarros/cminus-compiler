#ifndef TABELA_SIMBOLOS
#define TABELA_SIMBOLOS
#include "../analisadores/tokens.hpp"
#include <string>
#include <vector>
#include <optional>

struct No;

namespace tabela_simbolos {
    typedef enum {
        VOID,
        BOOL,
        INT,
        FLOAT,
        DOUBLE,
        CHAR,
        ERRO,
    } Tipos;

    enum class CategoriaSimbolo { ESCALAR, VETOR, FUNCAO };

    struct SimboloEscopo {
        std::string nome{};
        Tipos tipo{};
        std::string conteudo{};
        const No* declaracao{}; // No da AST, quando o simbolo vem do codigo-fonte.
        CategoriaSimbolo categoria = CategoriaSimbolo::ESCALAR;
        std::vector<CategoriaSimbolo> parametros{}; // Categorias na ordem da assinatura.
    };

    std::vector<std::vector<SimboloEscopo>> inicializa_pilha_simbolos();
    Tipos token_para_tipo(NomeToken nome_token);
    std::vector<SimboloEscopo>* busca_escopo(
        std::vector<std::vector<SimboloEscopo>> &pilha_simbolos,
        std::string nome
    );
    void adiciona_escopo(std::vector<std::vector<SimboloEscopo>> &pilha_simbolos);
    void remove_escopo(std::vector<std::vector<SimboloEscopo>> &pilha_simbolos);
    int retorna_indice_simbolo(
        std::vector<SimboloEscopo> &tabela_simbolos,
        std::string nome
    );
    SimboloEscopo* busca_simbolo(
        std::vector<std::vector<SimboloEscopo>> &pilha_simbolos,
        std::string nome
    );
    void adiciona_simbolo(
        std::vector<std::vector<SimboloEscopo>> &pilha_simbolos,
        std::string nome,
        NomeToken tipo_token,
        std::string conteudo,
        const No* declaracao = nullptr,
        CategoriaSimbolo categoria = CategoriaSimbolo::ESCALAR,
        std::vector<CategoriaSimbolo> parametros = {}
    );
    void atualiza_simbolo(
        std::vector<std::vector<SimboloEscopo>> &pilha_simbolos,
        std::string nome,
        std::string novo_conteudo
    );
    void remove_simbolo(
        std::vector<std::vector<SimboloEscopo>> &pilha_simbolos,
        std::string nome
    );
    void imprime_tabela_simbolos(
        const std::vector<std::vector<SimboloEscopo>> &pilha_simbolos
    );
}

#endif
