#include "analisador_semantico.hpp"
#include "ast.hpp"
#include "tabela_simbolos.hpp"
#include <cstddef>
#include <ostream>
#include <vector>

namespace {
    class Analisador {
    public:
        explicit Analisador(std::ostream& diagnosticos) : diagnosticos_(diagnosticos) {}

        int analisar(const No& programa) {
            tabela_simbolos::adiciona_simbolo(pilha_, "input", NomeToken::INT, {});
            tabela_simbolos::adiciona_simbolo(pilha_, "output", NomeToken::VOID, {});

            for (const auto& declaracao : programa.filhos) {
                // O no registrado guarda o retorno e os parametros da funcao.
                declarar(*declaracao);
                if (declaracao->tipo == TipoNo::DECL_FUNC) {
                    visitar_funcao(*declaracao);
                }
            }
            return erros_;
        }

    private:
        std::ostream& diagnosticos_;
        std::vector<std::vector<tabela_simbolos::SimboloEscopo>> pilha_ =
            tabela_simbolos::inicializa_pilha_simbolos();
        int erros_ = 0;

        std::ostream& erro_na_linha(int linha) {
            ++erros_;
            return diagnosticos_ << "ERRO SEMANTICO - LINHA " << linha << ": ";
        }

        void declarar(const No& declaracao) {
            auto& escopo_atual = pilha_.back();
            const int indice = tabela_simbolos::retorna_indice_simbolo(escopo_atual, declaracao.lexema);
            if (indice >= 0) {
                const No* anterior = escopo_atual[indice].declaracao;
                auto& erro = erro_na_linha(declaracao.linha);
                if (pilha_.size() == 1) {
                    erro << "declaracao global duplicada de '";
                } else {
                    erro << "declaracao duplicada no mesmo escopo de '";
                }
                erro << declaracao.lexema << "'";
                if (anterior) {
                    erro << " (primeira declaracao na linha " << anterior->linha << ")";
                } else {
                    erro << " (funcao predefinida)";
                }
                erro << ".\n";
            } else {
                const NomeToken tipo = declaracao.tipo_dado == TipoDado::VOID ? NomeToken::VOID : NomeToken::INT;
                tabela_simbolos::adiciona_simbolo(pilha_, declaracao.lexema, tipo, {}, &declaracao);
            }
            if (declaracao.tipo != TipoNo::DECL_FUNC && declaracao.tipo_dado == TipoDado::VOID) {
                erro_na_linha(declaracao.linha)
                    << "'" << declaracao.lexema << "' deve ser declarado com int.\n";
            }
        }

        void visitar_funcao(const No& funcao) {
            tabela_simbolos::adiciona_escopo(pilha_);
            for (std::size_t i = 0; i + 1 < funcao.filhos.size(); ++i) {
                declarar(*funcao.filhos[i]);
            }
            // O bloco externo compartilha o escopo dos parametros.
            visitar_filhos(*funcao.filhos.back());
            tabela_simbolos::remove_escopo(pilha_);
        }

        void visitar_filhos(const No& no) {
            for (const auto& filho : no.filhos) {
                visitar(*filho);
            }
        }

        void visitar(const No& no) {
            switch (no.tipo) {
                case TipoNo::BLOCO:
                    tabela_simbolos::adiciona_escopo(pilha_);
                    visitar_filhos(no);
                    tabela_simbolos::remove_escopo(pilha_);
                    return;

                case TipoNo::DECL_VAR:
                case TipoNo::DECL_VETOR:
                    declarar(no);
                    return;

                case TipoNo::ID:
                case TipoNo::ACESSO_VETOR:
                case TipoNo::CHAMADA:
                    if (!tabela_simbolos::busca_simbolo(pilha_, no.lexema)) {
                        erro_na_linha(no.linha)
                            << "'" << no.lexema << "' usado sem declaracao visivel.\n";
                    }
                    break;

                default:
                    break;
            }
            visitar_filhos(no);
        }
    };
}

namespace analisador_semantico {
    int analisar(const No& programa, std::ostream& diagnosticos) {
        return Analisador(diagnosticos).analisar(programa);
    }
}
