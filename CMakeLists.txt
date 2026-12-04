cmake_minimum_required(VERSION 3.16)
project(cminus_compiler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(compilador
  compilador.cpp
  analisadores/analisador_lexico.cpp
  analisadores/analisador_sintatico.cpp
  analisadores/analisador_semantico.cpp
  geracao_codigo/gerador_codigo_intermediario.cpp
  tabela_simbolos/tabela_simbolos.cpp
  analisadores/ast.cpp
  analisadores/analisador_sintatico.cpp
)

target_include_directories(compilador PRIVATE
  analisadores
  geracao_codigo
  tabela_simbolos
)

add_executable(teste_analisador_lexico
  tests/teste_analisador_lexico.cpp
  analisadores/analisador_lexico.cpp
)

add_executable(teste_simtable
  tests/teste_simtable.cpp
  tabela_simbolos/tabela_simbolos.cpp
)

add_executable(teste_ast
  tests/teste_ast.cpp
  analisadores/ast.cpp
)

add_executable(teste_analisador_sintatico
  tests/teste_analisador_sintatico.cpp
  analisadores/analisador_lexico.cpp
  analisadores/analisador_sintatico.cpp
  analisadores/ast.cpp
)

add_executable(teste_analisador_semantico
  tests/teste_analisador_semantico.cpp
  analisadores/analisador_lexico.cpp
  analisadores/analisador_sintatico.cpp
  analisadores/analisador_semantico.cpp
  analisadores/ast.cpp
  tabela_simbolos/tabela_simbolos.cpp
)

target_include_directories(teste_analisador_semantico PRIVATE tabela_simbolos)

add_executable(teste_gerador_codigo_intermediario
  tests/teste_gerador_codigo_intermediario.cpp
  analisadores/analisador_lexico.cpp
  analisadores/analisador_sintatico.cpp
  analisadores/analisador_semantico.cpp
  analisadores/ast.cpp
  geracao_codigo/gerador_codigo_intermediario.cpp
  tabela_simbolos/tabela_simbolos.cpp
)

target_include_directories(teste_gerador_codigo_intermediario PRIVATE analisadores tabela_simbolos)
