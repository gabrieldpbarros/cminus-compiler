#ifndef AST_HPP
#define AST_HPP

#include <iosfwd>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

/*
 * CONVENCOES DE CADA TIPO DE NO (o parser constroi, o semantico e o gerador
 * de codigo consomem)
 *
 * PROGRAMA      filhos = declaracoes globais (DECL_VAR, DECL_VETOR, DECL_FUNC)
 * DECL_VAR      lexema = nome, tipo_dado = int/void,  filhos = [] ou [expressao de inicializacao] (int x = 2;)
 * DECL_VETOR    lexema = nome, tipo_dado, valor = tamanho do vetor
 * DECL_FUNC     lexema = nome, tipo_dado = tipo de retorno,
 *               filhos = PARAM/PARAM_VETOR..., e por ultimo o BLOCO do corpo
 * PARAM         lexema = nome, tipo_dado
 * PARAM_VETOR   lexema = nome, tipo_dado (int a[])
 * BLOCO         filhos = declaracoes locais seguidas dos comandos
 *               (um ";" vazio vira BLOCO sem filhos)
 * IF            filhos = [condicao, then] ou [condicao, then, else]
 * WHILE         filhos = [condicao, corpo]
 * RETURN        filhos = [] ou [expressao]
 * ATRIBUICAO    filhos = [alvo (ID ou ACESSO_VETOR), expressao]
 * OP_BINARIA    lexema = operador ("+", "<=", ...), filhos = [esq, dir]
 * CHAMADA       lexema = nome da funcao, filhos = argumentos
 * ID            lexema = nome
 * ACESSO_VETOR  lexema = nome do vetor, filhos = [indice]
 * NUM           lexema = texto, valor = numero
 *
 * Um comando de expressao ("x = 1;") é so o nó da expressao dentro do BLOCO.
 */
enum class TipoNo {
    PROGRAMA,
    DECL_VAR,
    DECL_VETOR,
    DECL_FUNC,
    PARAM,
    PARAM_VETOR,
    BLOCO,
    IF,
    WHILE,
    RETURN,
    ATRIBUICAO,
    OP_BINARIA,
    CHAMADA,
    ID,
    ACESSO_VETOR,
    NUM
};

// Preenchido pelo parser nas declaracoes; o semantico pode preencher nas expressoes.
enum class TipoDado { NENHUM, INT, VOID };

struct No;
// unique_ptr: o nó "dono" libera os filhos sozinho, sem precisar de delete.
using NoPtr = std::unique_ptr<No>;

struct No {
    TipoNo tipo;
    std::string lexema;
    int linha = 0;
    int valor = 0;
    TipoDado tipo_dado = TipoDado::NENHUM;
    std::vector<NoPtr> filhos;

    No(TipoNo t, std::string l = "", int ln = 0)
        : tipo(t), lexema(std::move(l)), linha(ln) {}
};

NoPtr criar_no(TipoNo tipo, std::string lexema = "", int linha = 0);

std::string_view tipo_no_to_string(TipoNo tipo);
std::string_view tipo_dado_to_string(TipoDado tipo);

// Saida textual indentada (um no por linha).
void imprimir_ast(const No& no, std::ostream& os, int nivel = 0);

// Saida em Graphviz: dot -Tpng ast.dot -o ast.png
void gerar_dot(const No& raiz, std::ostream& os);

#endif