// Monta a mao a AST de:
//
//   int x;
//   void main(void) {
//       x = 1 + 2;
//   }
#include "../analisadores/ast.hpp"
#include <iostream>

int main() {
    auto programa = criar_no(TipoNo::PROGRAMA, "", 1);

    auto decl_x = criar_no(TipoNo::DECL_VAR, "x", 1);
    decl_x->tipo_dado = TipoDado::INT;
    programa->filhos.push_back(std::move(decl_x));

    auto func = criar_no(TipoNo::DECL_FUNC, "main", 2);
    func->tipo_dado = TipoDado::VOID;

    auto soma = criar_no(TipoNo::OP_BINARIA, "+", 3);
    auto um = criar_no(TipoNo::NUM, "1", 3);
    um->valor = 1;
    auto dois = criar_no(TipoNo::NUM, "2", 3);
    dois->valor = 2;
    soma->filhos.push_back(std::move(um));
    soma->filhos.push_back(std::move(dois));

    auto atrib = criar_no(TipoNo::ATRIBUICAO, "", 3);
    atrib->filhos.push_back(criar_no(TipoNo::ID, "x", 3));
    atrib->filhos.push_back(std::move(soma));

    auto corpo = criar_no(TipoNo::BLOCO, "", 2);
    corpo->filhos.push_back(std::move(atrib));
    func->filhos.push_back(std::move(corpo));

    programa->filhos.push_back(std::move(func));

    imprimir_ast(*programa, std::cout);
    std::cout << "\n--- DOT ---\n";
    gerar_dot(*programa, std::cout);
    return 0;
}