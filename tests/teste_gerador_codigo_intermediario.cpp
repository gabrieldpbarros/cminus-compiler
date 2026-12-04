#include "../analisadores/analisador_lexico.hpp"
#include "../analisadores/analisador_semantico.hpp"
#include "../analisadores/analisador_sintatico.hpp"
#include "../geracao_codigo/gerador_codigo_intermediario.hpp"
#include <iostream>
#include <sstream>
#include <string_view>
#include <vector>

namespace {
    struct Caso {
        std::string_view nome;
        std::string_view fonte;
        std::string_view esperado;
    };

    bool verificar(const Caso& caso) {
        std::vector<Token> tokens;
        int posicao = 0;
        Lexema lexema{};
        do {
            tokens.push_back(analisador_lexico::get_next_token(caso.fonte, posicao, &lexema));
        } while (tokens.back().name != NomeToken::END);

        int erros_sintaticos = 0;
        const auto ast = analisador_sintatico::analisar(tokens, erros_sintaticos);
        if (erros_sintaticos || analisador_semantico::analisar(*ast, std::cerr)) {
            std::cerr << caso.nome << ": a entrada deveria ser aceita.\n";
            return false;
        }

        std::ostringstream codigo;
        gerador_codigo_intermediario::gerar(*ast, codigo);
        const auto gerado = codigo.str();
        if (gerado == caso.esperado) {
            return true;
        }
        std::cerr << caso.nome << "\nEsperado:\n" << caso.esperado << "Gerado:\n" << gerado;
        return false;
    }
}

int main() {
    const Caso casos[] = {
        {"precedencia, inicializacao e sombreamento", R"(
            int x = 3;
            int f(int y) {
                int z = x + y * 2;
                { int x = z; z = x; }
                return z;
            }
            void main(void) { int y; y = 7; }
        )", R"((ALLOC, x, -, -)
(STORE, x, 3, -)
(FUN, int, f, -)
(ARG, int, y, f)
(ALLOC, z, f, -)
(LOAD, $t0, x, -)
(LOAD, $t1, y, -)
(MUL, $t2, $t1, 2)
(ADD, $t3, $t0, $t2)
(STORE, z, $t3, -)
(ALLOC, x$0, f, -)
(LOAD, $t4, z, -)
(STORE, x$0, $t4, -)
(LOAD, $t5, x$0, -)
(STORE, z, $t5, -)
(LOAD, $t6, z, -)
(RET, $t6, -, -)
(END, f, -, -)
(FUN, void, main, -)
(ALLOC, y$1, main, -)
(STORE, y$1, 7, -)
(END, main, -, -)
(HALT, -, -, -)
)"},
        {"desvios, laco e ordem do acesso indexado", R"(
            int v[3];
            void main(void) {
                int i = 0;
                while (i < 2) {
                    if (i == 0) v[i] = i = 1;
                    else i = i + 1;
                }
                if (v[0]) i = v[1];
            }
        )", R"((ALLOC, v, -, 3)
(FUN, void, main, -)
(ALLOC, i, main, -)
(STORE, i, 0, -)
(LAB, L0, -, -)
(LOAD, $t0, i, -)
(LESS, $t1, $t0, 2)
(IFF, $t1, L1, -)
(LOAD, $t2, i, -)
(EQUAL, $t3, $t2, 0)
(IFF, $t3, L2, -)
(LOAD, $t4, i, -)
(MUL, $t5, $t4, 4)
(STORE, i, 1, -)
(=[], 1, $t5, v)
(GOTO, L3, -, -)
(LAB, L2, -, -)
(LOAD, $t6, i, -)
(ADD, $t7, $t6, 1)
(STORE, i, $t7, -)
(LAB, L3, -, -)
(GOTO, L0, -, -)
(LAB, L1, -, -)
(MUL, $t8, 0, 4)
([]=, v, $t8, $t9)
(IFF, $t9, L4, -)
(MUL, $t10, 1, 4)
([]=, v, $t10, $t11)
(STORE, i, $t11, -)
(LAB, L4, -, -)
(END, main, -, -)
(HALT, -, -, -)
)"},
        {"chamadas aninhadas, efeitos e parametro vetor", R"(
            int ler(int v[], int i) { return v[i]; }
            int soma(int x, int y) { return x + y; }
            void main(void) {
                int a[2];
                int i = 1;
                a[0] = input();
                output(soma(i, ler(a, i = input())));
                return;
            }
        )", R"((FUN, int, ler, -)
(ARG, int[], v, ler)
(ARG, int, i, ler)
(LOAD, $t0, i, -)
(MUL, $t1, $t0, 4)
([]=, v, $t1, $t2)
(RET, $t2, -, -)
(END, ler, -, -)
(FUN, int, soma, -)
(ARG, int, x, soma)
(ARG, int, y, soma)
(LOAD, $t3, x, -)
(LOAD, $t4, y, -)
(ADD, $t5, $t3, $t4)
(RET, $t5, -, -)
(END, soma, -, -)
(FUN, void, main, -)
(ALLOC, a, main, 2)
(ALLOC, i$0, main, -)
(STORE, i$0, 1, -)
(MUL, $t6, 0, 4)
(CALL, $t7, input, 0)
(=[], $t7, $t6, a)
(LOAD, $t8, i$0, -)
(CALL, $t9, input, 0)
(STORE, i$0, $t9, -)
(PARAM, a, -, -)
(PARAM, $t9, -, -)
(CALL, $t10, ler, 2)
(PARAM, $t8, -, -)
(PARAM, $t10, -, -)
(CALL, $t11, soma, 2)
(PARAM, $t11, -, -)
(CALL, -, output, 1)
(RET, -, -, -)
(END, main, -, -)
(HALT, -, -, -)
)"},
        {"rotulos, funcoes e variaveis homonimas", R"(
            int L0(void) {
                if (input()) return 1;
                return 2;
            }
            int base = L0();
            void exibir(int exibir) { output(exibir); }
            void main(void) {
                int input = base;
                int L1 = input;
                exibir(L1);
            }
        )", R"((FUN, int, L0, -)
(CALL, $t0, input, 0)
(IFF, $t0, L1, -)
(RET, 1, -, -)
(LAB, L1, -, -)
(RET, 2, -, -)
(END, L0, -, -)
(ALLOC, base, -, -)
(CALL, $t1, L0, 0)
(STORE, base, $t1, -)
(FUN, void, exibir, -)
(ARG, int, exibir$0, exibir)
(LOAD, $t2, exibir$0, -)
(PARAM, $t2, -, -)
(CALL, -, output, 1)
(END, exibir, -, -)
(FUN, void, main, -)
(ALLOC, input$1, main, -)
(LOAD, $t3, base, -)
(STORE, input$1, $t3, -)
(ALLOC, L1$2, main, -)
(LOAD, $t4, input$1, -)
(STORE, L1$2, $t4, -)
(LOAD, $t5, L1$2, -)
(PARAM, $t5, -, -)
(CALL, -, exibir, 1)
(END, main, -, -)
(HALT, -, -, -)
)"},
        {"divisao, subtracao e demais relacionais", R"(
            void main(void) {
                8 / 2;
                8 - 2;
                8 != 2;
                8 <= 2;
                8 > 2;
                8 >= 2;
            }
        )", R"((FUN, void, main, -)
(DIV, $t0, 8, 2)
(SUB, $t1, 8, 2)
(NEQUAL, $t2, 8, 2)
(LEQ, $t3, 8, 2)
(GREATER, $t4, 8, 2)
(GEQ, $t5, 8, 2)
(END, main, -, -)
(HALT, -, -, -)
)"},
    };

    bool passou = true;
    for (const auto& caso : casos) {
        if (!verificar(caso)) {
            passou = false;
        }
    }
    if (!passou) {
        return 1;
    }
    std::cout << "Todos os casos da geracao de codigo intermediario passaram.\n";
    return 0;
}
