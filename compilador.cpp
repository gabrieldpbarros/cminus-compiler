#include <iostream>
#include <string>
#include <fstream>
#include <iterator>
#include "analisador_lexico.hpp"
#include "analisador_semantico.hpp"
#include "analisador_sintatico.hpp"
#include "gerador_codigo_intermediario.hpp"
#include "tokens.hpp"
#include <exception>
#include "ast.hpp"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "USO INADEQUADO. Insira o caminho do codigo como argumento.\n";
        std::cout << "  Exemplo: ./compilador programa.txt\n";
        return 1;
    }

    std::ifstream inf{ argv[1] };
    if (!inf) {
      std::cout << "ERRO. Nao foi possivel encontrar/abrir o arquivo " << argv[1] << '\n';
      return 1;
    }

    std::string code_string{
      std::istreambuf_iterator<char>{inf},
      std::istreambuf_iterator<char>{}
    };

    // 1. ANALISE LEXICA: transforma o codigo em um vetor de tokens, caso haja erro, para a execução
    std::vector<Token> tokens;
    Lexema lexema{};
    int i = 0;  // indice é atualizado no sintático
    try {
        Token token_atual{};
        do {
            token_atual = analisador_lexico::get_next_token(code_string, i, &lexema);
            tokens.push_back(token_atual);
        } while (token_atual.name != NomeToken::END);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }

    // 2. ANALISE SINTATICA: valida a gramatica e constroi a AST, se houver erro, nao há AST confiavel para as proximas etapas
    int erros_sintaticos = 0;
    NoPtr ast = analisador_sintatico::analisar(tokens, erros_sintaticos);
    if (erros_sintaticos > 0) {
        std::cout << erros_sintaticos
                  << " erro(s) sintatico(s). Compilacao interrompida.\n";
        return 1;
    }

    std::cout << "=== AST ===\n";
    imprimir_ast(*ast, std::cout);

    std::ofstream dotf{ "ast.dot" };
    if (dotf) gerar_dot(*ast, dotf);

    // 3. ANALISE SEMANTICA: percorre *ast, preenche a tabela e reporta erros semanticos.
    const int erros_semanticos = analisador_semantico::analisar(*ast, std::cerr);
    if (erros_semanticos > 0) {
        std::cerr << erros_semanticos
                  << " erro(s) semantico(s). Compilacao interrompida.\n";
        return 1;
    }

    // 4. CODIGO INTERMEDIARIO de 3 enderecos: percorre *ast e escreve em outf (codigo_intermediario.txt)
    std::ofstream outf{ "codigo_intermediario.txt" };
    if (!outf) {
        std::cout << "ERRO. Nao foi possivel gerar um arquivo de saida.\n";
        return 1;
    }
    gerador_codigo_intermediario::gerar(*ast, outf);
    outf.close();
    if (!outf) {
        std::cerr << "ERRO. Nao foi possivel escrever o codigo intermediario.\n";
        return 1;
    }

    return 0;
}
