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
comando `exit`, cadastro com `task`, execucao simples com `run <nome>` e
execucao sequencial com `run sequential tarefa1 tarefa2` e execucao paralela
com `run parallel tarefa1 tarefa2`. Tambem foi adicionado o comando
`workdir <diretorio>` para mudar a pasta usada nas proximas execucoes.

Ainda faltam as outras partes do enunciado, como pipe, redirecionamento,
e jobs em background.
