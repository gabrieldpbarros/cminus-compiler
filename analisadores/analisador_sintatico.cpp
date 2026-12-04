#include "analisador_sintatico.hpp"
#include <charconv>
#include <iostream>
#include <string>
#include <system_error>

/*
 * Gramatica de C- (EBNF) implementada aqui. { } = repeticao (while), [ ] = opcional (if).
 *
 * programa        -> declaracao { declaracao }
 * declaracao      -> tipo ID ( "(" params ")" composto | resto-var )
 * var-declaracao  -> tipo ID resto-var
 * resto-var       -> ( "[" NUM "]" | [ "=" expressao ] ) ";"
 * params          -> void | param { "," param }
 * param           -> tipo ID [ "[" "]" ]
 * composto        -> "{" { var-declaracao } { comando } "}"
 * comando         -> composto | selecao | iteracao | retorno | [ expressao ] ";"
 * selecao         -> if "(" expressao ")" comando [ else comando ]
 * iteracao        -> while "(" expressao ")" comando
 * retorno         -> return [ expressao ] ";"
 * expressao       -> simples-expr [ "=" expressao ]       (esq. deve ser variavel)
 * simples-expr    -> soma-expr [ relacional soma-expr ]
 * soma-expr       -> termo { ("+" | "-") termo }
 * termo           -> fator { ("*" | "/") fator }
 * fator           -> "(" expressao ")" | NUM | ID [ "(" args ")" | "[" expressao "]" ]
 * args            -> [ expressao { "," expressao } ]
 */

namespace analisador_sintatico{

// Lançada quando um erro é encontrado; capturada nos pontos de sincronizacao.
struct ErroSintatico {};

// Texto de cada token, usado nas mensagens de erro e como lexema dos operadores.
std::string texto_token(NomeToken n) {
    switch (n) {
        case NomeToken::ID:       return "identificador";
        case NomeToken::NUM:      return "numero";
        case NomeToken::SUM:      return "+";
        case NomeToken::SUB:      return "-";
        case NomeToken::MULT:     return "*";
        case NomeToken::DIV:      return "/";
        case NomeToken::END_LINE: return ";";
        case NomeToken::COMMA:    return ",";
        case NomeToken::O_PAR:    return "(";
        case NomeToken::C_PAR:    return ")";
        case NomeToken::O_COL:    return "[";
        case NomeToken::C_COL:    return "]";
        case NomeToken::O_CHV:    return "{";
        case NomeToken::C_CHV:    return "}";
        case NomeToken::ATT:      return "=";
        case NomeToken::COMP:     return "==";
        case NomeToken::DIFF:     return "!=";
        case NomeToken::LESS_THAN:return "<";
        case NomeToken::LESS_EQ:  return "<=";
        case NomeToken::MORE_THAN:return ">";
        case NomeToken::MORE_EQ:  return ">=";
        case NomeToken::END:      return "fim do arquivo";
        case NomeToken::IF:       return "if";
        case NomeToken::ELSE:     return "else";
        case NomeToken::WHILE:    return "while";
        case NomeToken::VOID:     return "void";
        case NomeToken::INT:      return "int";
        case NomeToken::RETURN:   return "return";
        default:                  return "token invalido";
    }
}

bool eh_relacional(NomeToken n) {
    return n == NomeToken::LESS_THAN || n == NomeToken::LESS_EQ ||
           n == NomeToken::MORE_THAN || n == NomeToken::MORE_EQ ||
           n == NomeToken::COMP || n == NomeToken::DIFF;
}

class Parser {
public:
    explicit Parser(const std::vector<Token>& tokens) : tokens_(tokens) {
        int ultima_linha = tokens_.empty() ? 0 : tokens_.back().linha;
        fim_ = Token{NomeToken::END, "", ultima_linha};
    }

    NoPtr programa() {
        auto raiz = criar_no(TipoNo::PROGRAMA, "", atual().linha);
        do {
            std::size_t antes = pos_;
            try {
                raiz->filhos.push_back(declaracao());
            } catch (const ErroSintatico&) {
                if (pos_ == antes) avanca();  // garante progresso (evita laco infinito)
                sincronizar_global();
            }
        } while (atual().name != NomeToken::END);
        return raiz;
    }

    int erros() const { return erros_; }

private:
    const std::vector<Token>& tokens_;
    Token fim_;
    std::size_t pos_ = 0;
    int erros_ = 0;

    // ---- utilitarios: espia/avanca/expect ----

    const Token& espia(std::size_t n) const {
        if (pos_ + n < tokens_.size()) return tokens_[pos_ + n];
        return fim_;
    }
    const Token& atual() const { return espia(0); }

    void avanca() {
        if (atual().name != NomeToken::END) pos_++;
    }

    [[noreturn]] void erro(const Token& t, const std::string& esperado) {
        std::string encontrado;
        if ((t.name == NomeToken::ID || t.name == NomeToken::NUM) && !t.content.empty())
            encontrado = t.content;
        else
            encontrado = texto_token(t.name);

        std::cerr << "ERRO SINTATICO: token inesperado \"" << encontrado
                  << "\", esperado \"" << esperado
                  << "\" - LINHA: " << t.linha << "\n";
        erros_++;
        throw ErroSintatico{};
    }

    [[noreturn]] void erro(const std::string& esperado) {
        erro(atual(), esperado);
    }

    int para_inteiro(const Token& token) {
        const char* fim = token.content.data() + token.content.size();
        int valor = 0;
        const auto resultado = std::from_chars(token.content.data(), fim, valor);
        if (resultado.ec != std::errc{} || resultado.ptr != fim) {
            erro(token, "numero inteiro representavel");
        }
        return valor;
    }

    // Consome o token se for o esperado e o devolve, senao, erro.
    Token expect(NomeToken esperado) {
        if (atual().name != esperado) erro(texto_token(esperado));
        Token t = atual();
        avanca();
        return t;
    }

    // recuperacao de erros

    void sincronizar_global() {
        while (atual().name != NomeToken::END &&
               atual().name != NomeToken::INT &&
               atual().name != NomeToken::VOID)
            avanca();
    }

    void sincronizar_comando() {
        while (true) {
            switch (atual().name) {
                case NomeToken::END:
                case NomeToken::C_CHV:
                case NomeToken::IF:
                case NomeToken::WHILE:
                case NomeToken::RETURN:
                case NomeToken::O_CHV:
                case NomeToken::INT:
                case NomeToken::VOID:
                    return;
                case NomeToken::END_LINE:
                    avanca();
                    return;
                default:
                    avanca();
            }
        }
    }

    // ---- declaracoes ----

    TipoDado tipo_especificador() {
        if (atual().name == NomeToken::INT)  { avanca(); return TipoDado::INT; }
        if (atual().name == NomeToken::VOID) { avanca(); return TipoDado::VOID; }
        erro("int ou void");
    }

    NoPtr declaracao() {
        TipoDado tipo = tipo_especificador();
        Token id = expect(NomeToken::ID);

        if (atual().name == NomeToken::O_PAR) {
            avanca();
            auto func = criar_no(TipoNo::DECL_FUNC, id.content, id.linha);
            func->tipo_dado = tipo;
            parametros(*func);
            expect(NomeToken::C_PAR);
            func->filhos.push_back(composto());
            return func;
        }
        return resto_declaracao_variavel(tipo, id);
    }

    // Depois de "tipo ID": dimensao de vetor ou inicializador escalar opcional.
    NoPtr resto_declaracao_variavel(TipoDado tipo, const Token& id) {
        NoPtr decl;
        if (atual().name == NomeToken::O_COL) {
            avanca();
            Token num = expect(NomeToken::NUM);
            expect(NomeToken::C_COL);
            decl = criar_no(TipoNo::DECL_VETOR, id.content, id.linha);
            decl->valor = para_inteiro(num);
        } else {
            decl = criar_no(TipoNo::DECL_VAR, id.content, id.linha);
            // inicializacao opcional: int x = <expressao>;
            if (atual().name == NomeToken::ATT) {
                avanca();
                decl->filhos.push_back(expressao());
            }
        }
        decl->tipo_dado = tipo;
        expect(NomeToken::END_LINE);
        return decl;
    }

    void parametros(No& func) {
        // "void" sozinho = sem parametros; "void" seguido de ID seria um param void
        if (atual().name == NomeToken::VOID && espia(1).name == NomeToken::C_PAR) {
            avanca();
            return;
        }
        func.filhos.push_back(parametro());
        while (atual().name == NomeToken::COMMA) {
            avanca();
            func.filhos.push_back(parametro());
        }
    }

    NoPtr parametro() {
        TipoDado tipo = tipo_especificador();
        Token id = expect(NomeToken::ID);
        NoPtr p;
        if (atual().name == NomeToken::O_COL) {
            avanca();
            expect(NomeToken::C_COL);
            p = criar_no(TipoNo::PARAM_VETOR, id.content, id.linha);
        } else {
            p = criar_no(TipoNo::PARAM, id.content, id.linha);
        }
        p->tipo_dado = tipo;
        return p;
    }

    // ---- comandos ----

    NoPtr composto() {
        Token abre = expect(NomeToken::O_CHV);
        auto bloco = criar_no(TipoNo::BLOCO, "", abre.linha);

        // declaracoes locais
        while (atual().name == NomeToken::INT || atual().name == NomeToken::VOID) {
            try {
                TipoDado tipo = tipo_especificador();
                Token id = expect(NomeToken::ID);
                bloco->filhos.push_back(resto_declaracao_variavel(tipo, id));
            } catch (const ErroSintatico&) {
                sincronizar_comando();
            }
        }

        // comandos
        while (atual().name != NomeToken::C_CHV && atual().name != NomeToken::END) {
            std::size_t antes = pos_;
            try {
                bloco->filhos.push_back(comando());
            } catch (const ErroSintatico&) {
                if (pos_ == antes) avanca();  // garante progresso
                sincronizar_comando();
            }
        }

        expect(NomeToken::C_CHV);
        return bloco;
    }

    NoPtr comando() {
        switch (atual().name) {
            case NomeToken::O_CHV:
                return composto();

            case NomeToken::IF: {
                Token t = atual();
                avanca();
                expect(NomeToken::O_PAR);
                auto no = criar_no(TipoNo::IF, "", t.linha);
                no->filhos.push_back(expressao());
                expect(NomeToken::C_PAR);
                no->filhos.push_back(comando());
                // dangling else: associa ao if mais proximo
                if (atual().name == NomeToken::ELSE) {
                    avanca();
                    no->filhos.push_back(comando());
                }
                return no;
            }

            case NomeToken::WHILE: {
                Token t = atual();
                avanca();
                expect(NomeToken::O_PAR);
                auto no = criar_no(TipoNo::WHILE, "", t.linha);
                no->filhos.push_back(expressao());
                expect(NomeToken::C_PAR);
                no->filhos.push_back(comando());
                return no;
            }

            case NomeToken::RETURN: {
                Token t = atual();
                avanca();
                auto no = criar_no(TipoNo::RETURN, "", t.linha);
                if (atual().name != NomeToken::END_LINE)
                    no->filhos.push_back(expressao());
                expect(NomeToken::END_LINE);
                return no;
            }

            case NomeToken::END_LINE: {
                Token t = atual();
                avanca();
                return criar_no(TipoNo::BLOCO, "", t.linha);  // ";" vazio
            }

            case NomeToken::ID:
            case NomeToken::NUM:
            case NomeToken::O_PAR: {
                NoPtr e = expressao();
                expect(NomeToken::END_LINE);
                return e;
            }

            default:
                erro("comando");
        }
    }

    // ---- expressoes ----

    NoPtr expressao() {
        NoPtr esq = simples_expressao();
        if (atual().name == NomeToken::ATT) {
            Token igual = atual();
            if (esq->tipo != TipoNo::ID && esq->tipo != TipoNo::ACESSO_VETOR)
                erro("variavel (identificador ou vetor) antes de =");
            avanca();
            auto no = criar_no(TipoNo::ATRIBUICAO, "", igual.linha);
            no->filhos.push_back(std::move(esq));
            no->filhos.push_back(expressao());  // associativa a direita
            return no;
        }
        return esq;
    }

    NoPtr simples_expressao() {
        NoPtr esq = soma_expressao();
        if (eh_relacional(atual().name)) {
            Token op = atual();
            avanca();
            auto no = criar_no(TipoNo::OP_BINARIA, texto_token(op.name), op.linha);
            no->filhos.push_back(std::move(esq));
            no->filhos.push_back(soma_expressao());
            return no;
        }
        return esq;
    }

    NoPtr soma_expressao() {
        NoPtr esq = termo();
        while (atual().name == NomeToken::SUM || atual().name == NomeToken::SUB) {
            Token op = atual();
            avanca();
            auto no = criar_no(TipoNo::OP_BINARIA, texto_token(op.name), op.linha);
            no->filhos.push_back(std::move(esq));
            no->filhos.push_back(termo());
            esq = std::move(no);  // associativa a esquerda
        }
        return esq;
    }

    NoPtr termo() {
        NoPtr esq = fator();
        while (atual().name == NomeToken::MULT || atual().name == NomeToken::DIV) {
            Token op = atual();
            avanca();
            auto no = criar_no(TipoNo::OP_BINARIA, texto_token(op.name), op.linha);
            no->filhos.push_back(std::move(esq));
            no->filhos.push_back(fator());
            esq = std::move(no);
        }
        return esq;
    }

    NoPtr fator() {
        switch (atual().name) {
            case NomeToken::O_PAR: {
                avanca();
                NoPtr e = expressao();
                expect(NomeToken::C_PAR);
                return e;
            }

            case NomeToken::NUM: {
                Token t = atual();
                avanca();
                auto no = criar_no(TipoNo::NUM, t.content, t.linha);
                no->valor = para_inteiro(t);
                return no;
            }

            case NomeToken::ID: {
                Token id = atual();
                avanca();

                if (atual().name == NomeToken::O_PAR) {  // chamada de funcao
                    avanca();
                    auto no = criar_no(TipoNo::CHAMADA, id.content, id.linha);
                    if (atual().name != NomeToken::C_PAR) {
                        no->filhos.push_back(expressao());
                        while (atual().name == NomeToken::COMMA) {
                            avanca();
                            no->filhos.push_back(expressao());
                        }
                    }
                    expect(NomeToken::C_PAR);
                    return no;
                }

                if (atual().name == NomeToken::O_COL) {  // acesso a vetor
                    avanca();
                    auto no = criar_no(TipoNo::ACESSO_VETOR, id.content, id.linha);
                    no->filhos.push_back(expressao());
                    expect(NomeToken::C_COL);
                    return no;
                }

                return criar_no(TipoNo::ID, id.content, id.linha);
            }

            default:
                erro("expressao");
        }
    }
};

}  // namespace

namespace analisador_sintatico {
    NoPtr analisar(const std::vector<Token>& tokens, int& total_erros) {
        Parser parser(tokens);
        NoPtr raiz = parser.programa();
        total_erros = parser.erros();
        return raiz;
    }
}
