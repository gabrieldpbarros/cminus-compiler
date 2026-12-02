#include <iostream>
#include <string>
#include <fstream>
#include <iterator>
#include "analisador_lexico.hpp"
#include "analisador_sintatico.hpp"
#include "analisador_semantico.hpp"
#include "tabela_simbolos.hpp"
#include "tokens.hpp"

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

    std::ofstream outf{ "codigo_intermediario.txt" };
    if (!outf) {
      std::cout << "ERRO. Nao foi possivel gerar um arquivo de saida.\n";
      return 1;
    }

    std::string code_string{
      std::istreambuf_iterator<char>{inf},
      std::istreambuf_iterator<char>{}
    };
    Token currToken{};
    Lexema lexema{};

    for (int i = 0; currToken.name != NomeToken::END;/*indice eh atualizado no scanner*/) {
      // provavelmente vai ser necessario alterar esta parte para juntar com
      // os outros analisadores
      if (currToken.name != NomeToken::END) {
        currToken = analisador_lexico::get_next_token(
          code_string,
          i,
          &lexema
        );
      }

      outf << '<' << analisador_lexico::token_to_string(currToken) << ", " << currToken.content << '>';
      outf << ' ';
    }

    return 0;
}
