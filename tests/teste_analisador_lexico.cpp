#include <cassert>
#include <iostream>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>
#include "../analisadores/tokens.hpp"
#include "../analisadores/analisador_lexico.hpp"

int main(int argc, char* argv[]) {
  {
    std::string_view codigo{"a/* * /\n ainda comentario */b/"};
    int indice = 0;
    Lexema lexema{};
    Token token = analisador_lexico::get_next_token(codigo, indice, &lexema);
    assert(token.name == NomeToken::ID && token.content == "a");
    token = analisador_lexico::get_next_token(codigo, indice, &lexema);
    assert(token.name == NomeToken::ID && token.content == "b" && token.linha == 2);
    token = analisador_lexico::get_next_token(codigo, indice, &lexema);
    assert(token.name == NomeToken::DIV);
    token = analisador_lexico::get_next_token(codigo, indice, &lexema);
    assert(token.name == NomeToken::END);

    indice = 0;
    token = analisador_lexico::get_next_token("/* fechado */", indice, &lexema);
    assert(token.name == NomeToken::END);

  }

  auto verifica_erro = [](std::string_view codigo, std::string_view esperado) {
    int indice = 0;
    Lexema lexema{};
    bool erro = false;
    try {
      analisador_lexico::get_next_token(codigo, indice, &lexema);
    } catch (const std::runtime_error& e) {
      assert(std::string_view{e.what()} == esperado);
      erro = true;
    }
    assert(erro);
  };
  verifica_erro("\n/* comentario\nsem fim", "ERRO LEXICO: \"/*\" - LINHA: 2");
  verifica_erro("\n\"abc", R"(ERRO LEXICO: "\"abc" - LINHA: 2)");
  verifica_erro("\n@", "ERRO LEXICO: \"@\" - LINHA: 2");

  if (argc < 2) {
    using namespace std::string_view_literals;
    std::vector<std::string_view> strings{
      "x = 1 + 2;"sv,
      "if (x) { return 0; }"sv,
      "while (i == 10) { x / 2; }"sv,
      "if"sv,
      "int x2;"sv,
      "float a = 1.7;"sv,
      "@"sv
    };
    
    for (unsigned i = 0; i < strings.size(); i++) {
      Token temp_token{};
      int index = 0;
      Lexema lexema{};
      
      while(temp_token.name != NomeToken::END) {
        using namespace analisador_lexico;
        temp_token = get_next_token(
          strings[i],
          index,
          &lexema
        );
        
        _print_token(temp_token);
      }
      std::cout << '\n';
    }
  } else {
    std::ifstream inf{ argv[1] };
    if (!inf) {
      std::cout << "Faltou colocar o nome do arquivo pra abrir, bobao.";
      return 1;
    }

    std::string strPlaceholder{
      std::istreambuf_iterator<char>{inf},
      std::istreambuf_iterator<char>{}
    };
    Token temp_token{};
    int index = 0;
    Lexema lexema{};

    while(temp_token.name != NomeToken::END) {
      using namespace analisador_lexico;
      temp_token = get_next_token(strPlaceholder, index, &lexema);
      _print_token(temp_token);
    }
    std::cout << '\n';
  }

  return 0;
}
