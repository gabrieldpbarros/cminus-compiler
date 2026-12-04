#include "analisador_semantico.hpp"
#include "ast.hpp"
#include "tabela_simbolos.hpp"
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <ostream>
#include <string_view>
#include <utility>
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

    std::optional<int> inteiro_constante(
        const No& no, const std::vector<std::vector<SimboloEscopo>>* pilha = nullptr
    ) {
        if (no.tipo == TipoNo::NUM) {
            return no.valor;
        }
        if (no.tipo == TipoNo::ID && pilha) {
            for (auto escopo = pilha->rbegin(); escopo != pilha->rend(); ++escopo) {
                for (const auto& simbolo : *escopo) {
                    if (simbolo.nome == no.lexema) {
                        if (simbolo.categoria == CategoriaSimbolo::ESCALAR && !simbolo.conteudo.empty()) {
                            return std::stoi(simbolo.conteudo);
                        }
                        return std::nullopt;
                    }
                }
            }
        }
        if (no.tipo != TipoNo::OP_BINARIA) {
            return std::nullopt;
        }

        const auto esquerda = inteiro_constante(*no.filhos[0], pilha);
        const auto direita = inteiro_constante(*no.filhos[1], pilha);
        if (!esquerda || !direita) {
            return std::nullopt;
        }

        // Usa um intermediario maior para detectar resultados fora do intervalo de int.
        const std::int64_t a = *esquerda;
        const std::int64_t b = *direita;
        const std::string_view op = no.lexema;
        if (op == "==") return a == b;
        if (op == "!=") return a != b;
        if (op == "<") return a < b;
        if (op == "<=") return a <= b;
        if (op == ">") return a > b;
        if (op == ">=") return a >= b;

        std::int64_t valor;
        if (op == "+") valor = a + b;
        else if (op == "-") valor = a - b;
        else if (op == "*") valor = a * b;
        else if (op == "/" && b != 0) valor = a / b;
        else return std::nullopt;

        if (valor < std::numeric_limits<int>::min() || valor > std::numeric_limits<int>::max()) {
            return std::nullopt;
        }
        return static_cast<int>(valor);
    }

    struct EscopoRegistrado {
        const No* origem = nullptr;
        std::size_t pai = 0;
        std::vector<SimboloEscopo> simbolos;
    };

    void escrever_simbolo(std::ostream& saida, const SimboloEscopo& simbolo) {
        const auto tipo = simbolo.tipo == tabela_simbolos::VOID ? "void" : "int";
        saida << "  " << simbolo.nome;
        switch (simbolo.categoria) {
            case CategoriaSimbolo::ESCALAR:
                saida << " | escalar | " << tipo;
                break;
            case CategoriaSimbolo::VETOR:
                saida << " | vetor | " << tipo << '[';
                if (simbolo.declaracao->tipo == TipoNo::DECL_VETOR) {
                    saida << simbolo.declaracao->valor;
                }
                saida << ']';
                break;
            case CategoriaSimbolo::FUNCAO:
                saida << " | funcao | " << tipo << '(';
                for (std::size_t i = 0; i < simbolo.parametros.size(); ++i) {
                    if (i > 0) saida << ", ";
                    saida << (simbolo.parametros[i] == CategoriaSimbolo::VETOR ? "int[]" : "int");
                }
                saida << ')';
                break;
        }
        if (const auto* declaracao = simbolo.declaracao) {
            saida << " | linha " << declaracao->linha;
            if (declaracao->tipo == TipoNo::PARAM || declaracao->tipo == TipoNo::PARAM_VETOR) {
                saida << " (parametro)";
            }
        } else {
            saida << " | predefinida";
        }
        if (simbolo.categoria == CategoriaSimbolo::ESCALAR) {
            saida << " | valor " << (simbolo.conteudo.empty() ? "desconhecido" : simbolo.conteudo);
        }
        saida << '\n';
    }

    class Analisador {
    public:
        Analisador(std::ostream& diagnosticos, std::ostream* tabela)
            : diagnosticos_(diagnosticos), tabela_(tabela) {}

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
            validar_main(programa);
            if (erros_ == 0 && tabela_) {
                escrever_tabela(*tabela_);
            }
            return erros_;
        }

    private:
        std::ostream& diagnosticos_;
        std::ostream* tabela_;
        std::vector<std::vector<SimboloEscopo>> pilha_ =
            tabela_simbolos::inicializa_pilha_simbolos();
        std::vector<EscopoRegistrado> escopos_{1};
        std::size_t indice_escopo_ = 0;
        int erros_ = 0;
        bool simulando_valores_ = false;

        using Valores = std::vector<std::vector<std::string>>;

        Valores guardar_valores() const {
            Valores valores;
            for (const auto& escopo : pilha_) {
                auto& itens = valores.emplace_back();
                for (const auto& simbolo : escopo) itens.push_back(simbolo.conteudo);
            }
            return valores;
        }

        void restaurar_valores(const Valores& valores) {
            for (std::size_t i = 0; i < pilha_.size(); ++i) {
                for (std::size_t j = 0; j < pilha_[i].size(); ++j) {
                    pilha_[i][j].conteudo = valores[i][j];
                }
            }
        }

        void unir_valores(const Valores& primeiro, const Valores& segundo) {
            for (std::size_t i = 0; i < pilha_.size(); ++i) {
                for (std::size_t j = 0; j < pilha_[i].size(); ++j) {
                    pilha_[i][j].conteudo = primeiro[i][j] == segundo[i][j] ? primeiro[i][j] : "";
                }
            }
        }

        void abrir_escopo(const No& origem) {
            tabela_simbolos::adiciona_escopo(pilha_);
            if (tabela_ && !simulando_valores_) {
                escopos_.push_back({&origem, indice_escopo_, {}});
                indice_escopo_ = escopos_.size() - 1;
            }
        }

        void fechar_escopo() {
            if (tabela_ && !simulando_valores_) {
                auto& escopo = escopos_[indice_escopo_];
                escopo.simbolos = std::move(pilha_.back());
                indice_escopo_ = escopo.pai;
            }
            tabela_simbolos::remove_escopo(pilha_);
        }

        void escrever_tabela(std::ostream& saida) const {
            for (std::size_t i = 0; i < escopos_.size(); ++i) {
                const auto& escopo = escopos_[i];
                saida << "Escopo " << i;
                if (const auto* origem = escopo.origem) {
                    if (origem->tipo == TipoNo::DECL_FUNC) {
                        saida << " (funcao " << origem->lexema;
                    } else {
                        saida << " (bloco";
                    }
                    saida << ", linha " << origem->linha << ", pai " << escopo.pai << "):\n";
                } else {
                    saida << " (global):\n";
                }
                for (const auto& simbolo : i == 0 ? pilha_.front() : escopo.simbolos) {
                    escrever_simbolo(saida, simbolo);
                }
            }
        }

        std::ostream& erro_na_linha(int linha) {
            ++erros_;
            return diagnosticos_ << "ERRO SEMANTICO - LINHA " << linha << ": ";
        }

        void validar_main(const No& programa) {
            const auto* simbolo = tabela_simbolos::busca_simbolo(pilha_, "main");
            if (!simbolo) {
                erro_na_linha(programa.linha) << "O programa deve declarar void main(void).\n";
                return;
            }

            const No& main = *simbolo->declaracao;
            if (simbolo->categoria != CategoriaSimbolo::FUNCAO ||
                simbolo->tipo != tabela_simbolos::VOID || !simbolo->parametros.empty()) {
                erro_na_linha(main.linha) << "A declaracao de main deve ser void main(void).\n";
            } else if (&main != programa.filhos.back().get()) {
                erro_na_linha(main.linha) << "void main(void) deve ser a ultima declaracao do programa.\n";
            }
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
                std::string conteudo;
                // shortcut: so valores comprovadamente iguais em todos os caminhos sao preservados.
                if (declaracao.tipo == TipoNo::DECL_VAR && !declaracao.filhos.empty()) {
                    if (const auto valor = inteiro_constante(*declaracao.filhos.front(), &pilha_)) {
                        conteudo = std::to_string(*valor);
                    }
                }
                tabela_simbolos::adiciona_simbolo(
                    pilha_, declaracao.lexema, tipo, std::move(conteudo), &declaracao,
                    categoria_da_declaracao(declaracao.tipo), categorias_dos_parametros(declaracao)
                );
            }
            if (declaracao.tipo != TipoNo::DECL_FUNC && declaracao.tipo_dado == TipoDado::VOID) {
                erro_na_linha(declaracao.linha)
                    << "'" << declaracao.lexema << "' deve ser declarado com int.\n";
            }
            if (declaracao.tipo == TipoNo::DECL_VETOR && declaracao.valor <= 0) {
                erro_na_linha(declaracao.linha)
                    << "O vetor '" << declaracao.lexema << "' deve ter tamanho positivo.\n";
            }
            if (declaracao.tipo == TipoNo::DECL_VAR && !declaracao.filhos.empty()) {
                const No& inicializador = *declaracao.filhos.front();
                exigir_inteiro(inicializador, tipo_da_expressao(inicializador),
                    "O inicializador de '" + declaracao.lexema + "'");
            }
        }

        void visitar_funcao(const No& funcao) {
            abrir_escopo(funcao);
            for (std::size_t i = 0; i + 1 < funcao.filhos.size(); ++i) {
                declarar(*funcao.filhos[i]);
            }
            // O bloco externo compartilha o escopo dos parametros.
            const bool pode_chegar_ao_fim = visitar_bloco(*funcao.filhos.back(), funcao);
            fechar_escopo();
            if (funcao.tipo_dado == TipoDado::INT && pode_chegar_ao_fim) {
                erro_na_linha(funcao.linha)
                    << "A funcao '" << funcao.lexema << "' pode terminar sem retornar um valor int.\n";
            }
        }

        bool visitar_bloco(const No& bloco, const No& funcao) {
            bool pode_chegar_ao_fim = true;
            for (const auto& filho : bloco.filhos) {
                // Visita tambem comandos inalcancaveis para conferir nomes e tipos.
                const bool pode_continuar = visitar_comando(*filho, funcao);
                pode_chegar_ao_fim = pode_chegar_ao_fim && pode_continuar;
            }
            return pode_chegar_ao_fim;
        }

        bool visitar_condicional(const No& no, const No& funcao) {
            const No& condicao = *no.filhos.front();
            const bool condicao_valida = exigir_inteiro(condicao, tipo_da_expressao(condicao), "A condicao");
            const auto constante = condicao_valida ? inteiro_constante(condicao, &pilha_) : std::nullopt;
            const auto antes = guardar_valores();
            const bool pode_continuar = visitar_comando(*no.filhos[1], funcao);
            const auto depois_then = guardar_valores();
            restaurar_valores(antes);
            if (no.tipo == TipoNo::WHILE) {
                bool terminou = false;
                bool retornou = false;
                if (constante && *constante != 0 && erros_ == 0) {
                    const bool simulacao_anterior = simulando_valores_;
                    simulando_valores_ = true;
                    Valores invariantes = antes;
                    // shortcut: limite evita travar em lacos infinitos; ampliar com analise de ponto fixo se necessario.
                    for (int iteracao = 0; iteracao < 1000; ++iteracao) {
                        const auto teste = inteiro_constante(condicao, &pilha_);
                        if (!teste) break;
                        if (*teste == 0) {
                            terminou = true;
                            break;
                        }
                        if (!visitar_comando(*no.filhos[1], funcao)) {
                            terminou = true;
                            retornou = true;
                            break;
                        }
                        const auto atuais = guardar_valores();
                        for (std::size_t i = 0; i < invariantes.size(); ++i) {
                            for (std::size_t j = 0; j < invariantes[i].size(); ++j) {
                                if (atuais[i][j] != antes[i][j]) invariantes[i][j].clear();
                            }
                        }
                    }
                    simulando_valores_ = simulacao_anterior;
                    if (!terminou) restaurar_valores(invariantes);
                } else {
                    unir_valores(antes, depois_then);
                }
                if (terminou) return !retornou;
                // Um teste literal sempre verdadeiro nao sai sem um return no corpo.
                return inteiro_constante(condicao).value_or(0) == 0;
            }

            const bool pode_continuar_no_senao = no.filhos.size() == 2 ||
                visitar_comando(*no.filhos[2], funcao);
            const auto depois_else = guardar_valores();
            if (constante) {
                restaurar_valores(*constante ? depois_then : depois_else);
            } else if (!pode_continuar) {
                restaurar_valores(depois_else);
            } else if (!pode_continuar_no_senao) {
                restaurar_valores(depois_then);
            } else {
                unir_valores(depois_then, depois_else);
            }
            if (constante) {
                return *constante != 0 ? pode_continuar : pode_continuar_no_senao;
            }
            return pode_continuar || pode_continuar_no_senao;
        }

        bool visitar_comando(const No& no, const No& funcao) {
            switch (no.tipo) {
                case TipoNo::BLOCO: {
                    abrir_escopo(no);
                    const bool pode_continuar = visitar_bloco(no, funcao);
                    fechar_escopo();
                    return pode_continuar;
                }

                case TipoNo::DECL_VAR:
                case TipoNo::DECL_VETOR:
                    declarar(no);
                    return true;

                case TipoNo::IF:
                case TipoNo::WHILE:
                    return visitar_condicional(no, funcao);

                case TipoNo::RETURN:
                    validar_retorno(no, funcao);
                    return false;

                default:
                    if (tipo_da_expressao(no) == TipoExpressao::VETOR) {
                        erro_na_linha(no.linha) << "O vetor '" << no.lexema
                                                << "' exige um indice quando usado como comando.\n";
                    }
                    return true;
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

        void validar_retorno(const No& retorno, const No& funcao) {
            const auto& nome = funcao.lexema;
            const bool exige_valor = funcao.tipo_dado == TipoDado::INT;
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
                    if (!esquerda_valida || !direita_valida) {
                        return TipoExpressao::ERRO;
                    }
                    if (atribuicao && esquerda.tipo == TipoNo::ID) {
                        auto* simbolo = tabela_simbolos::busca_simbolo(pilha_, esquerda.lexema);
                        if (simbolo && simbolo->categoria == CategoriaSimbolo::ESCALAR) {
                            const int indice_global = tabela_simbolos::retorna_indice_simbolo(
                                pilha_.front(), esquerda.lexema);
                            const bool global = indice_global >= 0 &&
                                &pilha_.front()[indice_global] == simbolo;
                            // A funcao pode nao ser chamada; seu efeito sobre uma global nao e certo.
                            const auto valor = global ? std::nullopt : inteiro_constante(direita, &pilha_);
                            simbolo->conteudo = valor ? std::to_string(*valor) : "";
                        }
                    }
                    return TipoExpressao::INT;
                }
                default:
                    return TipoExpressao::ERRO;
            }
        }
    };
}

namespace analisador_semantico {
    int analisar(const No& programa, std::ostream& diagnosticos, std::ostream* tabela) {
        return Analisador(diagnosticos, tabela).analisar(programa);
    }
}
