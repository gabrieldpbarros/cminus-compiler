// Roda o lexico sobre um programa C- e passa os tokens ao parser.
// Troque o texto de "programa" para testar casos aceitos e rejeitados.
#include "../analisadores/analisador_lexico.hpp"
#include "../analisadores/analisador_sintatico.hpp"
#include <exception>
#include <iostream>
#include <string>
#include <vector>

int main() {
    const std::string programa = R"C(
int x;
int v[10];

void main(void) {
    int y;
    y = 1 + 2 * 3;
    if (y == 7) x = 1; else x = 2;
    while (x == 1) { x = 2; }
    v[0] = (y + 1) * 2;
}
)C";

    std::vector<Token> tokens;
    Lexema lexema;
    int indice = 0;
    try {
        while (true) {
            Token t = analisador_lexico::get_next_token(programa, indice, &lexema);
            tokens.push_back(t);
            if (t.name == NomeToken::END) break;
        }
    } catch (const std::exception& e) {
        std::cerr << "ERRO LEXICO: " << e.what() << "\n";
        return 1;
    }

    int erros = 0;
    NoPtr arvore = analisador_sintatico::analisar(tokens, erros);

    imprimir_ast(*arvore, std::cout);
    if (erros > 0) {
        std::cerr << "\n" << erros << " erro(s) sintatico(s)\n";
        return 1;
    }
    return 0;
}