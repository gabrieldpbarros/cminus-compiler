#include "gerador_codigo_intermediario.hpp"
#include "ast.hpp"
#include <cstddef>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {
    std::string_view operacao_binaria(std::string_view operador) {
        if (operador == "+") return "ADD";
        if (operador == "-") return "SUB";
        if (operador == "*") return "MUL";
        if (operador == "/") return "DIV";
        if (operador == "==") return "EQUAL";
        if (operador == "!=") return "NEQUAL";
        if (operador == "<") return "LESS";
        if (operador == "<=") return "LEQ";
        if (operador == ">") return "GREATER";
        if (operador == ">=") return "GEQ";
        throw std::logic_error("Operador binario desconhecido na GCI.");
    }

    struct Variavel {
        std::string nome;
        bool vetor;
    };

    class Gerador {
    public:
        explicit Gerador(std::ostream& destino) : destino_(destino) {}

        void gerar_programa(const No& programa) {
            for (const auto& declaracao : programa.filhos) {
                if (declaracao->tipo == TipoNo::DECL_FUNC) {
                    retornos_.emplace(declaracao->lexema, declaracao->tipo_dado);
                }
            }
            gerar_bloco(programa);
            emitir("HALT");
        }

    private:
        std::ostream& destino_;
        std::vector<std::unordered_map<std::string, Variavel>> escopos_{1};
        std::unordered_set<std::string> nomes_emitidos_;
        std::unordered_map<std::string, TipoDado> retornos_{
            {"input", TipoDado::INT}, {"output", TipoDado::VOID}
        };
        std::string funcao_ = "-";
        std::size_t proximo_temporario_ = 0;
        std::size_t proximo_nome_ = 0;
        std::size_t proximo_rotulo_ = 0;

        void emitir(std::string_view op, std::string_view arg1 = "-",
                    std::string_view arg2 = "-", std::string_view resultado = "-") {
            destino_ << '(' << op << ", " << arg1 << ", " << arg2 << ", " << resultado << ")\n";
        }

        std::string temporario() {
            return "$t" + std::to_string(proximo_temporario_++);
        }

        bool reservar_nome(const std::string& nome) {
            return retornos_.count(nome) == 0 && nomes_emitidos_.insert(nome).second;
        }

        std::string rotulo() {
            std::string nome;
            do {
                nome = "L" + std::to_string(proximo_rotulo_++);
            } while (!reservar_nome(nome));
            return nome;
        }

        const Variavel& registrar(const No& no) {
            std::string nome = no.lexema;
            if (!reservar_nome(nome)) {
                // O caractere '$' nao faz parte dos identificadores da linguagem.
                nome += '$' + std::to_string(proximo_nome_++);
            }
            const bool vetor = no.tipo == TipoNo::DECL_VETOR || no.tipo == TipoNo::PARAM_VETOR;
            return escopos_.back().emplace(no.lexema, Variavel{nome, vetor}).first->second;
        }

        const Variavel& resolver(const No& no) const {
            for (auto escopo = escopos_.rbegin(); escopo != escopos_.rend(); ++escopo) {
                const auto declaracao = escopo->find(no.lexema);
                if (declaracao != escopo->end()) {
                    return declaracao->second;
                }
            }
            throw std::logic_error("Variavel '" + no.lexema + "' sem armazenamento na GCI.");
        }

        void gerar_declaracao(const No& no) {
            const auto& variavel = registrar(no);
            if (variavel.vetor) {
                emitir("ALLOC", variavel.nome, funcao_, std::to_string(no.valor));
            } else {
                emitir("ALLOC", variavel.nome, funcao_);
                if (!no.filhos.empty()) {
                    const auto valor = gerar_expressao(*no.filhos.front());
                    emitir("STORE", variavel.nome, valor);
                }
            }
        }

        void gerar_funcao(const No& no) {
            funcao_ = no.lexema;
            emitir("FUN", tipo_dado_to_string(no.tipo_dado), funcao_);
            escopos_.emplace_back();
            for (std::size_t i = 0; i + 1 < no.filhos.size(); ++i) {
                const auto& parametro = registrar(*no.filhos[i]);
                emitir("ARG", parametro.vetor ? "int[]" : "int", parametro.nome, funcao_);
            }
            gerar_bloco(*no.filhos.back());
            escopos_.pop_back();
            emitir("END", funcao_);
            funcao_ = "-";
        }

        void gerar_bloco(const No& no) {
            for (const auto& filho : no.filhos) {
                gerar_comando(*filho);
            }
        }

        void gerar_if(const No& no) {
            const auto condicao = gerar_expressao(*no.filhos[0]);
            const auto ramo_falso = rotulo();
            emitir("IFF", condicao, ramo_falso);
            gerar_comando(*no.filhos[1]);

            if (no.filhos.size() == 2) {
                emitir("LAB", ramo_falso);
                return;
            }

            const auto fim = rotulo();
            emitir("GOTO", fim);
            emitir("LAB", ramo_falso);
            gerar_comando(*no.filhos[2]);
            emitir("LAB", fim);
        }

        void gerar_while(const No& no) {
            const auto inicio = rotulo();
            const auto fim = rotulo();
            emitir("LAB", inicio);
            const auto condicao = gerar_expressao(*no.filhos[0]);
            emitir("IFF", condicao, fim);
            gerar_comando(*no.filhos[1]);
            emitir("GOTO", inicio);
            emitir("LAB", fim);
        }

        void gerar_comando(const No& no) {
            switch (no.tipo) {
                case TipoNo::DECL_VAR:
                case TipoNo::DECL_VETOR:
                    gerar_declaracao(no);
                    break;
                case TipoNo::DECL_FUNC:
                    gerar_funcao(no);
                    break;
                case TipoNo::BLOCO:
                    escopos_.emplace_back();
                    gerar_bloco(no);
                    escopos_.pop_back();
                    break;
                case TipoNo::RETURN:
                    emitir("RET", no.filhos.empty() ? "-" : gerar_expressao(*no.filhos.front()));
                    break;
                case TipoNo::IF:
                    gerar_if(no);
                    break;
                case TipoNo::WHILE:
                    gerar_while(no);
                    break;
                default:
                    gerar_expressao(no);
                    break;
            }
        }

        std::string deslocamento_vetor(const No& acesso) {
            const auto indice = gerar_expressao(*acesso.filhos.front());
            const auto deslocamento = temporario();
            // O inteiro da representacao intermediaria ocupa 4 bytes.
            emitir("MUL", deslocamento, indice, "4");
            return deslocamento;
        }

        std::string gerar_atribuicao(const No& no) {
            const No& alvo = *no.filhos[0];
            const bool indexado = alvo.tipo == TipoNo::ACESSO_VETOR;
            const auto& variavel = resolver(alvo);
            const auto deslocamento = indexado ? deslocamento_vetor(alvo) : std::string{};
            const auto valor = gerar_expressao(*no.filhos[1]);
            if (indexado) {
                emitir("=[]", valor, deslocamento, variavel.nome);
            } else {
                emitir("STORE", variavel.nome, valor);
            }
            return valor;
        }

        std::string gerar_chamada(const No& no) {
            std::vector<std::string> argumentos;
            argumentos.reserve(no.filhos.size());
            for (const auto& filho : no.filhos) {
                argumentos.push_back(gerar_expressao(*filho));
            }
            // Cada CALL recebe seu proprio grupo contiguo de PARAM.
            for (const auto& argumento : argumentos) {
                emitir("PARAM", argumento);
            }
            const bool retorna_valor = retornos_.at(no.lexema) == TipoDado::INT;
            const std::string resultado = retorna_valor ? temporario() : "-";
            emitir("CALL", resultado, no.lexema, std::to_string(argumentos.size()));
            return resultado;
        }

        std::string gerar_expressao(const No& no) {
            switch (no.tipo) {
                case TipoNo::NUM:
                    return std::to_string(no.valor);
                case TipoNo::ID: {
                    const auto& variavel = resolver(no);
                    if (variavel.vetor) {
                        return variavel.nome;
                    }
                    const auto valor = temporario();
                    emitir("LOAD", valor, variavel.nome);
                    return valor;
                }
                case TipoNo::OP_BINARIA: {
                    const auto esquerda = gerar_expressao(*no.filhos[0]);
                    const auto direita = gerar_expressao(*no.filhos[1]);
                    const auto valor = temporario();
                    emitir(operacao_binaria(no.lexema), valor, esquerda, direita);
                    return valor;
                }
                case TipoNo::ACESSO_VETOR: {
                    const auto deslocamento = deslocamento_vetor(no);
                    const auto valor = temporario();
                    emitir("[]=", resolver(no).nome, deslocamento, valor);
                    return valor;
                }
                case TipoNo::ATRIBUICAO:
                    return gerar_atribuicao(no);
                case TipoNo::CHAMADA:
                    return gerar_chamada(no);
                default:
                    throw std::logic_error("No nao suportado na GCI.");
            }
        }
    };
}

void gerador_codigo_intermediario::gerar(const No& programa, std::ostream& destino) {
    Gerador(destino).gerar_programa(programa);
}
