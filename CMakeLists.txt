cmake_minimum_required(VERSION 3.16)
project(cminus_compiler LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(compilador
  compilador.cpp
  analisadores/analisador_lexico.cpp
  analisadores/analisador_sintatico.cpp
  analisadores/analisador_semantico.cpp
  tabela_simbolos/tabela_simbolos.cpp
)

target_include_directories(compilador PRIVATE
  analisadores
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