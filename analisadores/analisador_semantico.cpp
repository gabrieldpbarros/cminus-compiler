#include "analisador_semantico.hpp"
#include "ast.hpp"
#include <ostream>
#include <string_view>
#include <unordered_map>

namespace analisador_semantico {
    int analisar(const No& programa, std::ostream& diagnosticos) {
        std::unordered_map<std::string_view, const No*> globais;
        int erros = 0;

        // Cada filho direto de PROGRAMA e uma declaracao global em ordem de origem.
        for (const auto& filho : programa.filhos) {
            const No& declaracao = *filho;
            const auto [simbolo, inserido] = globais.emplace(declaracao.lexema, &declaracao);
            if (!inserido) {
                diagnosticos << "ERRO SEMANTICO - LINHA " << declaracao.linha
                             << ": declaracao global duplicada de '" << declaracao.lexema
                             << "' (primeira declaracao na linha " << simbolo->second->linha
                             << ").\n";
                ++erros;
            }

            if (declaracao.tipo != TipoNo::DECL_FUNC && declaracao.tipo_dado == TipoDado::VOID) {
                diagnosticos << "ERRO SEMANTICO - LINHA " << declaracao.linha
                             << ": '" << declaracao.lexema << "' deve ser declarado com int.\n";
                ++erros;
            }
        }

        return erros;
    }
}
