#include "analisador_semantico.hpp"
#include "ast.hpp"
#include "tabela_simbolos.hpp"
#include <cstddef>
#include <ostream>
#include <string_view>
#include <vector>

namespace {
    using tabela_simbolos::CategoriaSimbolo;
    using tabela_simbolos::SimboloEscopo;

    enum class TipoExpressao { ERRO, INT, VOID, VETOR };

    CategoriaSimbolo categoria_da_declaracao(TipoNo tipo) {
        switch (tipo) {
            case TipoNo::DECL_FUNC: return CategoriaSimbolo::FUNCAO;
            case TipoNo::DECL_VETOR:
            case TipoNo::PARAM_VETOR: return CategoriaSimbolo::VETOR;
            default: return CategoriaSimbolo::ESCALAR;
        }
    }

    std::vector<CategoriaSimbolo> categorias_dos_parametros(const No& declaracao) {
        std::vector<CategoriaSimbolo> parametros;
        if (declaracao.tipo == TipoNo::DECL_FUNC) {
            // O ultimo filho e o bloco do corpo.
            for (std::size_t i = 0; i + 1 < declaracao.filhos.size(); ++i) {
                parametros.push_back(categoria_da_declaracao(declaracao.filhos[i]->tipo));
            }
        }
        return parametros;
    }

    std::string_view nome_do_tipo(TipoExpressao tipo) {
        switch (tipo) {
            case TipoExpressao::INT: return "int";
            case TipoExpressao::VOID: return "void";
            case TipoExpressao::VETOR: return "vetor de int";
            default: return "tipo invalido";
        }
    }

    class Analisador {
    public:
        explicit Analisador(std::ostream& diagnosticos) : diagnosticos_(diagnosticos) {}

        int analisar(const No& programa) {
            tabela_simbolos::adiciona_simbolo(
                pilha_, "input", NomeToken::INT, {}, nullptr, CategoriaSimbolo::FUNCAO
            );
            tabela_simbolos::adiciona_simbolo(
                pilha_, "output", NomeToken::VOID, {}, nullptr, CategoriaSimbolo::FUNCAO,
                {CategoriaSimbolo::ESCALAR}
            );

            for (const auto& declaracao : programa.filhos) {
                declarar(*declaracao);
                if (declaracao->tipo == TipoNo::DECL_FUNC) {
                    visitar_funcao(*declaracao);
                }
            }
            return erros_;
        }

    private:
        std::ostream& diagnosticos_;
        std::vector<std::vector<SimboloEscopo>> pilha_ =
            tabela_simbolos::inicializa_pilha_simbolos();
        const No* funcao_atual_ = nullptr;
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
                tabela_simbolos::adiciona_simbolo(
                    pilha_, declaracao.lexema, tipo, {}, &declaracao,
                    categoria_da_declaracao(declaracao.tipo), categorias_dos_parametros(declaracao)
                );
            }
            if (declaracao.tipo != TipoNo::DECL_FUNC && declaracao.tipo_dado == TipoDado::VOID) {
                erro_na_linha(declaracao.linha)
                    << "'" << declaracao.lexema << "' deve ser declarado com int.\n";
            }
        }

        void visitar_funcao(const No& funcao) {
            funcao_atual_ = &funcao;
            tabela_simbolos::adiciona_escopo(pilha_);
            for (std::size_t i = 0; i + 1 < funcao.filhos.size(); ++i) {
                declarar(*funcao.filhos[i]);
            }
            // O bloco externo compartilha o escopo dos parametros.
            visitar_filhos(*funcao.filhos.back());
            tabela_simbolos::remove_escopo(pilha_);
            funcao_atual_ = nullptr;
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

                case TipoNo::IF:
                case TipoNo::WHILE: {
                    const No& condicao = *no.filhos.front();
                    exigir_inteiro(condicao, tipo_da_expressao(condicao), "A condicao");
                    for (std::size_t i = 1; i < no.filhos.size(); ++i) {
                        visitar(*no.filhos[i]);
                    }
                    return;
                }

                case TipoNo::RETURN:
                    validar_retorno(no);
                    return;

                default:
                    if (tipo_da_expressao(no) == TipoExpressao::VETOR) {
                        erro_na_linha(no.linha) << "O vetor '" << no.lexema
                                                << "' exige um indice quando usado como comando.\n";
                    }
                    return;
            }
        }

        const SimboloEscopo* buscar_simbolo(const No& no) {
            const auto* simbolo = tabela_simbolos::busca_simbolo(pilha_, no.lexema);
            if (!simbolo) {
                erro_na_linha(no.linha) << "'" << no.lexema << "' usado sem declaracao visivel.\n";
            }
            return simbolo;
        }

        bool exigir_inteiro(const No& no, TipoExpressao tipo, std::string_view contexto) {
            switch (tipo) {
                case TipoExpressao::INT:
                    return true;
                case TipoExpressao::VETOR:
                    erro_na_linha(no.linha) << contexto << " exige int, mas encontrou o vetor '"
                                            << no.lexema << "'.\n";
                    return false;
                case TipoExpressao::VOID:
                    erro_na_linha(no.linha) << contexto << " exige int, mas a funcao '"
                                            << no.lexema << "' retorna void.\n";
                    return false;
                case TipoExpressao::ERRO:
                    return false;
            }
            return false;
        }

        void validar_retorno(const No& retorno) {
            const auto& nome = funcao_atual_->lexema;
            const bool exige_valor = funcao_atual_->tipo_dado == TipoDado::INT;
            if (retorno.filhos.empty()) {
                if (exige_valor) {
                    erro_na_linha(retorno.linha) << "A funcao '" << nome
                                                 << "' deve retornar um valor int.\n";
                }
                return;
            }

            const No& valor = *retorno.filhos.front();
            const TipoExpressao tipo = tipo_da_expressao(valor);
            if (exige_valor) {
                exigir_inteiro(valor, tipo, "O retorno da funcao '" + nome + "'");
            } else if (tipo != TipoExpressao::ERRO) {
                erro_na_linha(retorno.linha) << "A funcao void '" << nome
                                             << "' permite apenas 'return;' sem valor.\n";
            }
        }

        TipoExpressao tipo_do_identificador(const No& no) {
            const auto* simbolo = buscar_simbolo(no);
            if (!simbolo) {
                return TipoExpressao::ERRO;
            }
            if (simbolo->categoria == CategoriaSimbolo::FUNCAO) {
                erro_na_linha(no.linha) << "A funcao '" << no.lexema
                                        << "' precisa ser chamada com parenteses.\n";
                return TipoExpressao::ERRO;
            }
            if (simbolo->tipo != tabela_simbolos::INT) {
                return TipoExpressao::ERRO;
            }
            return simbolo->categoria == CategoriaSimbolo::VETOR ? TipoExpressao::VETOR : TipoExpressao::INT;
        }

        TipoExpressao tipo_do_acesso_vetor(const No& no) {
            const No& indice = *no.filhos.front();
            const bool indice_valido = exigir_inteiro(indice, tipo_da_expressao(indice), "O indice");
            const auto* simbolo = buscar_simbolo(no);
            if (!simbolo) {
                return TipoExpressao::ERRO;
            }
            if (simbolo->categoria != CategoriaSimbolo::VETOR) {
                erro_na_linha(no.linha) << "'" << no.lexema << "' nao e um vetor.\n";
                return TipoExpressao::ERRO;
            }
            return indice_valido && simbolo->tipo == tabela_simbolos::INT
                ? TipoExpressao::INT : TipoExpressao::ERRO;
        }

        const SimboloEscopo* buscar_funcao_da_chamada(const No& no) {
            const auto* simbolo = buscar_simbolo(no);
            if (!simbolo) {
                return nullptr;
            }
            if (simbolo->categoria != CategoriaSimbolo::FUNCAO) {
                erro_na_linha(no.linha) << "'" << no.lexema << "' nao e uma funcao.\n";
                return nullptr;
            }
            if (no.filhos.size() != simbolo->parametros.size()) {
                erro_na_linha(no.linha) << "A funcao '" << no.lexema << "' espera "
                                        << simbolo->parametros.size() << " argumento(s), mas recebeu "
                                        << no.filhos.size() << ".\n";
                return nullptr;
            }
            return simbolo;
        }

        TipoExpressao tipo_da_chamada(const No& no) {
            const auto* funcao = buscar_funcao_da_chamada(no);
            bool chamada_valida = funcao != nullptr;
            for (std::size_t i = 0; i < no.filhos.size(); ++i) {
                const No& argumento = *no.filhos[i];
                const auto tipo = tipo_da_expressao(argumento);
                if (tipo == TipoExpressao::ERRO) {
                    chamada_valida = false;
                    continue;
                }
                if (funcao) {
                    const auto esperado = funcao->parametros[i] == CategoriaSimbolo::VETOR
                        ? TipoExpressao::VETOR : TipoExpressao::INT;
                    if (tipo != esperado) {
                        erro_na_linha(argumento.linha) << "O argumento " << i + 1 << " da funcao '"
                            << no.lexema << "' exige " << nome_do_tipo(esperado)
                            << ", mas recebeu " << nome_do_tipo(tipo) << ".\n";
                        chamada_valida = false;
                    }
                }
            }
            if (!chamada_valida) {
                return TipoExpressao::ERRO;
            }
            return funcao->tipo == tabela_simbolos::VOID ? TipoExpressao::VOID : TipoExpressao::INT;
        }

        TipoExpressao tipo_da_expressao(const No& no) {
            switch (no.tipo) {
                case TipoNo::NUM:
                    return TipoExpressao::INT;
                case TipoNo::ID:
                    return tipo_do_identificador(no);
                case TipoNo::ACESSO_VETOR:
                    return tipo_do_acesso_vetor(no);
                case TipoNo::CHAMADA:
                    return tipo_da_chamada(no);
                case TipoNo::ATRIBUICAO:
                case TipoNo::OP_BINARIA: {
                    const No& esquerda = *no.filhos[0];
                    const No& direita = *no.filhos[1];
                    const auto tipo_esquerda = tipo_da_expressao(esquerda);
                    const auto tipo_direita = tipo_da_expressao(direita);
                    const bool atribuicao = no.tipo == TipoNo::ATRIBUICAO;
                    const bool esquerda_valida = exigir_inteiro(esquerda, tipo_esquerda,
                        atribuicao ? "O destino da atribuicao" : "O operando esquerdo");
                    const bool direita_valida = exigir_inteiro(direita, tipo_direita,
                        atribuicao ? "O valor da atribuicao" : "O operando direito");
                    return esquerda_valida && direita_valida ? TipoExpressao::INT : TipoExpressao::ERRO;
                }
                default:
                    return TipoExpressao::ERRO;
            }
        }
    };
}

namespace analisador_semantico {
    int analisar(const No& programa, std::ostream& diagnosticos) {
        return Analisador(diagnosticos).analisar(programa);
    }
}
