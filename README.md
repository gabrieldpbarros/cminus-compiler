# Compilador C-

<p>
<samp>
Desenvolvido por <a href="https://github.com/davi-ssantos">Davi de Souza</a>, <a href="https://github.com/EnzoSalvini">Enzo Salvini</a> e <a href="https://github.com/gabrieldpbarros">Gabriel Delgado</a>.
</samp>
</p>

## Instruções de execução

> [!WARNING]
> Certifique-se de ter o [CMake](https://cmake.org/download/) instalado para montar o compilador corretamente.

Clone o repositório e selecione o diretório raiz:

```bash
$ git clone git@github.com:gabrieldpbarros/cminus-compiler.git
$ cd cminus-compiler
```

Gere os arquivos da build e compile:

```bash
$ cmake -S . -B build
$ cmake --build build
```

Por fim, execute o compilador fornecendo um arquivo de texto como argumento:

```bash
$ ./build/compilador <ARQUIVO.TXT>
```

## Debugging

É possível montar uma build de debug com

```bash
$ cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
$ cmake --build build-debug
```

A partir disso, basta abrir o executável no depurador de preferência.
