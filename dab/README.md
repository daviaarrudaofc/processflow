# processflow

Implementacao inicial do ProcessFlow para a disciplina de Sistemas Operacionais.

## Arquivos

- `processflow.c`: codigo principal.
- `Makefile`: compilacao, limpeza e teste simples.

## Compilar

```sh
make
```

## Executar

Modo interativo:

```sh
./processflow
```

Modo workflow:

```sh
./processflow arquivo.pf
```

## Teste rapido

```sh
make test
```

Nesta primeira parte foram feitos: prompt interativo, leitura de workflow,
comando `exit`, cadastro com `task` e execucao simples com `run <nome>`.

Ainda faltam as outras partes do enunciado, como sequencial/paralelo, pipe,
redirecionamento, workdir e jobs em background.
