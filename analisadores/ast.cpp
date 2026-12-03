#include "ast.hpp"
#include <iostream>

NoPtr criar_no(TipoNo tipo, std::string lexema, int linha) {
    return std::make_unique<No>(tipo, std::move(lexema), linha);
}

std::string_view tipo_no_to_string(TipoNo tipo) {
    switch (tipo) {
        case TipoNo::PROGRAMA:     return "PROGRAMA";
        case TipoNo::DECL_VAR:     return "DECL_VAR";
        case TipoNo::DECL_VETOR:   return "DECL_VETOR";
        case TipoNo::DECL_FUNC:    return "DECL_FUNC";
        case TipoNo::PARAM:        return "PARAM";
        case TipoNo::PARAM_VETOR:  return "PARAM_VETOR";
        case TipoNo::BLOCO:        return "BLOCO";
        case TipoNo::IF:           return "IF";
        case TipoNo::WHILE:        return "WHILE";
        case TipoNo::RETURN:       return "RETURN";
        case TipoNo::ATRIBUICAO:   return "ATRIBUICAO";
        case TipoNo::OP_BINARIA:   return "OP_BINARIA";
        case TipoNo::CHAMADA:      return "CHAMADA";
        case TipoNo::ID:           return "ID";
        case TipoNo::ACESSO_VETOR: return "ACESSO_VETOR";
        case TipoNo::NUM:          return "NUM";
    }
    return "DESCONHECIDO";
}

std::string_view tipo_dado_to_string(TipoDado tipo) {
    switch (tipo) {
        case TipoDado::NENHUM: return "";
        case TipoDado::INT:    return "int";
        case TipoDado::VOID:   return "void";
    }
    return "";
}

void imprimir_ast(const No& no, std::ostream& os, int nivel) {
    os << std::string(nivel * 2, ' ') << tipo_no_to_string(no.tipo);
    if (!no.lexema.empty())
        os << " '" << no.lexema << "'";
    if (no.tipo_dado != TipoDado::NENHUM)
        os << " [" << tipo_dado_to_string(no.tipo_dado) << "]";
    if (no.tipo == TipoNo::DECL_VETOR)
        os << " tamanho=" << no.valor;
    os << " (linha " << no.linha << ")\n";

    for (const auto& filho : no.filhos)
        imprimir_ast(*filho, os, nivel + 1);
}

// --- Graphviz ---------------------------------------------------------------

static std::string escapar(const std::string& texto) {
    std::string saida;
    for (char c : texto) {
        if (c == '"' || c == '\\') saida.push_back('\\');
        saida.push_back(c);
    }
    return saida;
}

// Devolve o id do nó criado para que o pai possa ligar a ele.
static int dot_no(const No& no, std::ostream& os, int& contador) {
    int id = contador++;
    os << "  n" << id << " [label=\"" << tipo_no_to_string(no.tipo);
    if (!no.lexema.empty())
        os << "\\n" << escapar(no.lexema);
    if (no.tipo_dado != TipoDado::NENHUM)
        os << "\\n[" << tipo_dado_to_string(no.tipo_dado) << "]";
    os << "\"];\n";

    for (const auto& filho : no.filhos) {
        int id_filho = dot_no(*filho, os, contador);
        os << "  n" << id << " -> n" << id_filho << ";\n";
    }
    return id;
}

void gerar_dot(const No& raiz, std::ostream& os) {
    int contador = 0;
    os << "digraph AST {\n  node [shape=box];\n";
    dot_no(raiz, os, contador);
    os << "}\n";
}