#include "../analisadores/analisador_lexico.hpp"
#include "../analisadores/analisador_semantico.hpp"
#include "../analisadores/analisador_sintatico.hpp"
#include <iostream>
#include <optional>
#include <sstream>
#include <string_view>
#include <vector>

namespace {
    struct Caso {
        std::string_view nome;
        std::string_view fonte;
        int erros_sintaticos;
        int erros_semanticos;
        std::string_view mensagem{};
        std::optional<std::string_view> tabela{};
    };

    bool verificar(const Caso& caso) {
        std::vector<Token> tokens;
        int posicao = 0;
        Lexema lexema{};
        do {
            tokens.push_back(analisador_lexico::get_next_token(caso.fonte, posicao, &lexema));
        } while (tokens.back().name != NomeToken::END);

        std::ostringstream diagnosticos;
        int erros_sintaticos = 0;
        auto* stderr_anterior = std::cerr.rdbuf(diagnosticos.rdbuf());
        const auto ast = analisador_sintatico::analisar(tokens, erros_sintaticos);
        std::cerr.rdbuf(stderr_anterior);

        std::ostringstream tabela;
        const int erros_semanticos = erros_sintaticos == 0
            ? analisador_semantico::analisar(*ast, diagnosticos, caso.tabela ? &tabela : nullptr) : 0;
        const auto saida = diagnosticos.str();
        const auto tabela_gerada = tabela.str();
        if (erros_sintaticos == caso.erros_sintaticos &&
            erros_semanticos == caso.erros_semanticos &&
            saida.find(caso.mensagem) != std::string::npos &&
            (!caso.tabela || tabela_gerada == *caso.tabela)) {
            return true;
        }
        std::cerr << caso.nome << ": " << erros_sintaticos << " erro(s) sintatico(s), "
                  << erros_semanticos << " semantico(s).\n" << saida;
        if (caso.tabela) {
            std::cerr << "Tabela esperada:\n" << *caso.tabela << "Tabela gerada:\n" << tabela_gerada;
        }
        return false;
    }
}

int main() {
    const Caso casos[] = {
        {"recursao, vetores, funcoes predefinidas e escopos", R"(
            int dados[2];
            int soma(int v[], int i) {
                if (i == 0) return v[0];
                else return v[i] + soma(v, i - 1);
            }
            void main(void) {
                { int dados; dados = input(); }
                dados[0] = input();
                output(soma(dados, 0));
            }
        )", 0, 0},
        {"inicializadores globais e locais", R"(
            int base = 2;
            void main(void) {
                int x = input() + base; // Usa uma global e uma funcao predefinida.
                output(x);
            }
        )", 0, 0},
        {"valores constantes de escalares",
         "int x = 0001; void main(void) { int y = 2 + 3; int z = input(); }",
         0, 0, {}, R"(Escopo 0 (global):
  input | funcao | int() | predefinida
  output | funcao | void(int) | predefinida
  x | escalar | int | linha 1 | valor 1
  main | funcao | void() | linha 1
Escopo 1 (funcao main, linha 1, pai 0):
  y | escalar | int | linha 1 | valor 5
  z | escalar | int | linha 1 | valor desconhecido
)"},
        {"atribuicoes sequenciais",
         "void main(void) { int iff; int if1; int Int; int my_if_var; "
         "iff = 001; if1 = iff + 2; Int = if1 * 3; my_if_var = Int + iff; "
         "if (my_if_var < 20) output(Int); else output(iff); }",
         0, 0, {}, R"(Escopo 0 (global):
  input | funcao | int() | predefinida
  output | funcao | void(int) | predefinida
  main | funcao | void() | linha 1
Escopo 1 (funcao main, linha 1, pai 0):
  iff | escalar | int | linha 1 | valor 1
  if1 | escalar | int | linha 1 | valor 3
  Int | escalar | int | linha 1 | valor 9
  my_if_var | escalar | int | linha 1 | valor 10
)"},
        {"atribuicao condicional incerta",
         "void main(void) { int x = 1; if (input()) x = 2; }",
         0, 0, {}, R"(Escopo 0 (global):
  input | funcao | int() | predefinida
  output | funcao | void(int) | predefinida
  main | funcao | void() | linha 1
Escopo 1 (funcao main, linha 1, pai 0):
  x | escalar | int | linha 1 | valor desconhecido
)"},
        {"condicao calculada com escalar",
         "void main(void) { int x = 10; if (x < 20) x = x + 5; }",
         0, 0, {}, R"(Escopo 0 (global):
  input | funcao | int() | predefinida
  output | funcao | void(int) | predefinida
  main | funcao | void() | linha 1
Escopo 1 (funcao main, linha 1, pai 0):
  x | escalar | int | linha 1 | valor 15
)"},
        {"ramos com mesmo valor e laco com variavel independente",
         "void main(void) { int x = 1; int y = 7; if (input()) x = 2; else x = 2; "
         "while (input()) y = y + 1; }",
         0, 0, {}, R"(Escopo 0 (global):
  input | funcao | int() | predefinida
  output | funcao | void(int) | predefinida
  main | funcao | void() | linha 1
Escopo 1 (funcao main, linha 1, pai 0):
  x | escalar | int | linha 1 | valor 2
  y | escalar | int | linha 1 | valor desconhecido
)"},
        {"laco finito",
         "void main(void) { int x = 10; int y = 2; while (x > 0) { y = y + x; x = x - 1; } }",
         0, 0, {}, R"(Escopo 0 (global):
  input | funcao | int() | predefinida
  output | funcao | void(int) | predefinida
  main | funcao | void() | linha 1
Escopo 1 (funcao main, linha 1, pai 0):
  x | escalar | int | linha 1 | valor 0
  y | escalar | int | linha 1 | valor 57
Escopo 2 (bloco, linha 1, pai 1):
)"},
        {"global alterada por funcao e sombra local",
         "int g = 1; int h = 1; void f(void) { int h; g = 2; h = 3; } void main(void) {}",
         0, 0, {}, R"(Escopo 0 (global):
  input | funcao | int() | predefinida
  output | funcao | void(int) | predefinida
  g | escalar | int | linha 1 | valor desconhecido
  h | escalar | int | linha 1 | valor 1
  f | funcao | void() | linha 1
  main | funcao | void() | linha 1
Escopo 1 (funcao f, linha 1, pai 0):
  h | escalar | int | linha 1 | valor 3
Escopo 2 (funcao main, linha 1, pai 0):
)"},
        {"inicializador antes da declaracao",
         "int x = y; int y = 1; void main(void) {}", 0, 1, "'y' usado sem declaracao visivel"},
        {"inicializador com retorno void",
         "void main(void) { int x = output(1); }", 0, 1, "O inicializador de 'x' exige int", ""},
        {"exportacao de escopos",
         R"(int x;
int ler(int dados[], int i) {
    int x;
    { int x; }
    return dados[i];
}
void main(void) { int a[2]; output(ler(a, 0)); }
)", 0, 0, {}, R"(Escopo 0 (global):
  input | funcao | int() | predefinida
  output | funcao | void(int) | predefinida
  x | escalar | int | linha 1 | valor desconhecido
  ler | funcao | int(int[], int) | linha 2
  main | funcao | void() | linha 7
Escopo 1 (funcao ler, linha 2, pai 0):
  dados | vetor | int[] | linha 2 (parametro)
  i | escalar | int | linha 2 (parametro) | valor desconhecido
  x | escalar | int | linha 3 | valor desconhecido
Escopo 2 (bloco, linha 4, pai 1):
  x | escalar | int | linha 4 | valor desconhecido
Escopo 3 (funcao main, linha 7, pai 0):
  a | vetor | int[2] | linha 7
)"},
        {"parametro e variavel no mesmo escopo",
         "void f(int x) { int x; } void main(void) {}", 0, 1, "declaracao duplicada"},
        {"chamada antes da declaracao",
         "void f(void) { g(); } void g(void) {} void main(void) {}", 0, 1, "sem declaracao visivel"},
        {"elemento em parametro vetor",
         "void f(int v[]) {} void main(void) { int a[2]; f(a[0]); }", 0, 1, "exige vetor de int"},
        {"input com argumento",
         "void main(void) { input(1); }", 0, 1, "espera 0 argumento(s)"},
        {"output como valor",
         "void main(void) { int x; x = output(1); }", 0, 1, "retorna void"},
        {"return sem valor em int",
         "int f(void) { return; } void main(void) {}", 0, 1, "deve retornar um valor int"},
        {"return com valor em void",
         "void main(void) { return 1; }", 0, 1, "sem valor"},
        {"programa sem main",
         "int f(void) { return 0; }", 0, 1, "deve declarar void main(void)"},
        {"assinatura de main",
         "void main(int x) {}", 0, 1, "A declaracao de main deve ser void main(void)"},
        {"main seguido de outra declaracao",
         "void main(void) {} int x;", 0, 1, "ultima declaracao"},
        {"funcao int vazia",
         "int f(void) {} void main(void) {}", 0, 1, "pode terminar sem retornar"},
        {"if com ramo sem retorno",
         "int f(int x) { if (x) return 1; } void main(void) {}", 0, 1, "pode terminar sem retornar"},
        {"laco que pode ser pulado",
         "int f(int x) { while (x) { return 1; } } void main(void) {}", 0, 1, "pode terminar sem retornar"},
        {"condicao constante e laco sem saida",
         "int f(void) { if (2 * 3 > 4) return 1; } int g(void) { while (1) {} } void main(void) {}", 0, 0},
        {"vetores globais e locais vazios",
         "int a[0]; void main(void) { int b[0]; }", 0, 2, "tamanho positivo"},
        {"literal fracionario",
         "void main(void) { output(1.5); }", 1, 0, "1.5"},
        {"dimensao fracionaria",
         "int a[2.5]; void main(void) {}", 1, 0, "2.5"},
        {"literal fora do intervalo",
         "void main(void) { output(999999999999999999999999); }", 1, 0, "numero inteiro representavel"},
    };

    int falhas = 0;
    for (const auto& caso : casos) {
        if (!verificar(caso)) {
            ++falhas;
        }
    }
    if (falhas > 0) {
        return 1;
    }
    std::cout << "Todos os casos do analisador semantico passaram.\n";
    return 0;
}
