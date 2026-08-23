#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>

#define MAX_LINE 512
#define MAX_ARGS 32
#define MAX_TASKS 32
#define MAX_JOBS 32

typedef struct {
    char nome[64];
    char arquivo_entrada[128];
    char arquivo_saida[128];
    int usar_append;
    char *argumentos[MAX_ARGS];
    int qtd_argumentos;
} Tarefa;

typedef struct {
    int id;
    pid_t pid;
    char nome_tarefa[64];
    int rodando;
} Job;

Tarefa tarefas[MAX_TASKS];
int total_tarefas = 0;
Job jobs[MAX_JOBS];
int total_jobs = 0;
int proximo_job = 1;

void liberar_tarefa(Tarefa *tarefa) {
    int i;

    for (i = 0; i < tarefa->qtd_argumentos; i++) {
        free(tarefa->argumentos[i]);
        tarefa->argumentos[i] = NULL;
    }

    tarefa->qtd_argumentos = 0;
    tarefa->nome[0] = '\0';
    tarefa->arquivo_entrada[0] = '\0';
    tarefa->arquivo_saida[0] = '\0';
    tarefa->usar_append = 0;
}

Tarefa *procurar_tarefa(const char *nome) {
    int i;

    for (i = 0; i < total_tarefas; i++) {
        if (strcmp(tarefas[i].nome, nome) == 0) {
            return &tarefas[i];
        }
    }

    return NULL;
}

void salvar_tarefa(char **partes, int quantidade) {
    Tarefa *tarefa;
    int i;

    if (quantidade < 3) {
        printf("erro: uso: task <nome> <programa> [argumentos...]\n");
        return;
    }

    tarefa = procurar_tarefa(partes[1]);
    if (tarefa == NULL) {
        if (total_tarefas == MAX_TASKS) {
            printf("erro: limite de tarefas atingido\n");
            return;
        }

        tarefa = &tarefas[total_tarefas++];
    } else {
        liberar_tarefa(tarefa);
    }

    strncpy(tarefa->nome, partes[1], sizeof(tarefa->nome) - 1);
    tarefa->nome[sizeof(tarefa->nome) - 1] = '\0';
    tarefa->arquivo_entrada[0] = '\0';
    tarefa->arquivo_saida[0] = '\0';
    tarefa->usar_append = 0;
    tarefa->qtd_argumentos = quantidade - 2;

    for (i = 0; i < tarefa->qtd_argumentos; i++) {
        tarefa->argumentos[i] = strdup(partes[i + 2]);
        if (tarefa->argumentos[i] == NULL) {
            printf("erro: memoria insuficiente\n");
            tarefa->qtd_argumentos = i;
            liberar_tarefa(tarefa);
            return;
        }
    }

    tarefa->argumentos[tarefa->qtd_argumentos] = NULL;
}

void redirecionar_entrada(Tarefa *tarefa) {
    int arquivo;

    if (tarefa->arquivo_entrada[0] == '\0') {
        return;
    }

    arquivo = open(tarefa->arquivo_entrada, O_RDONLY);
    if (arquivo < 0) {
        perror(tarefa->arquivo_entrada);
        exit(1);
    }

    if (dup2(arquivo, STDIN_FILENO) < 0) {
        perror("dup2");
        close(arquivo);
        exit(1);
    }

    close(arquivo);
}

void redirecionar_saida(Tarefa *tarefa) {
    int arquivo;
    int modo;

    if (tarefa->arquivo_saida[0] == '\0') {
        return;
    }

    modo = O_WRONLY | O_CREAT;
    if (tarefa->usar_append) {
        modo = modo | O_APPEND;
    } else {
        modo = modo | O_TRUNC;
    }

    arquivo = open(tarefa->arquivo_saida, modo, 0644);
    if (arquivo < 0) {
        perror(tarefa->arquivo_saida);
        exit(1);
    }

    if (dup2(arquivo, STDOUT_FILENO) < 0) {
        perror("dup2");
        close(arquivo);
        exit(1);
    }

    close(arquivo);
}

void definir_entrada(char **partes, int quantidade) {
    Tarefa *tarefa;

    if (quantidade != 3) {
        printf("erro: uso: input <tarefa> <arquivo>\n");
        return;
    }

    tarefa = procurar_tarefa(partes[1]);
    if (tarefa == NULL) {
        printf("erro: tarefa nao encontrada: %s\n", partes[1]);
        return;
    }

    strncpy(tarefa->arquivo_entrada, partes[2], sizeof(tarefa->arquivo_entrada) - 1);
    tarefa->arquivo_entrada[sizeof(tarefa->arquivo_entrada) - 1] = '\0';
}

void definir_saida(char **partes, int quantidade, int append) {
    Tarefa *tarefa;

    if (quantidade != 3) {
        if (append) {
            printf("erro: uso: append <tarefa> <arquivo>\n");
        } else {
            printf("erro: uso: output <tarefa> <arquivo>\n");
        }
        return;
    }

    tarefa = procurar_tarefa(partes[1]);
    if (tarefa == NULL) {
        printf("erro: tarefa nao encontrada: %s\n", partes[1]);
        return;
    }

    strncpy(tarefa->arquivo_saida, partes[2], sizeof(tarefa->arquivo_saida) - 1);
    tarefa->arquivo_saida[sizeof(tarefa->arquivo_saida) - 1] = '\0';
    tarefa->usar_append = append;
}

void executar_tarefa(const char *nome) {
    Tarefa *tarefa;
    pid_t pid;

    tarefa = procurar_tarefa(nome);
    if (tarefa == NULL) {
        printf("erro: tarefa nao encontrada: %s\n", nome);
        return;
    }

    pid = fork();
    if (pid < 0) {
        perror("fork");
        return;
    }

    if (pid == 0) {
        redirecionar_entrada(tarefa);
        redirecionar_saida(tarefa);
        execvp(tarefa->argumentos[0], tarefa->argumentos);
        perror(tarefa->argumentos[0]);
        exit(127);
    }

    if (waitpid(pid, NULL, 0) < 0) {
        perror("waitpid");
        return;
    }
}

void executar_sequencial(char **partes, int quantidade) {
    int i;

    if (quantidade < 3) {
        printf("erro: uso: run sequential <tarefa1> [tarefa2...]\n");
        return;
    }

    for (i = 2; i < quantidade; i++) {
        executar_tarefa(partes[i]);
    }
}

void executar_paralelo(char **partes, int quantidade) {
    pid_t pids[MAX_ARGS];
    Tarefa *tarefa;
    int total_pids = 0;
    int i;

    if (quantidade < 3) {
        printf("erro: uso: run parallel <tarefa1> [tarefa2...]\n");
        return;
    }

    for (i = 2; i < quantidade; i++) {
        tarefa = procurar_tarefa(partes[i]);
        if (tarefa == NULL) {
            printf("erro: tarefa nao encontrada: %s\n", partes[i]);
            continue;
        }

        pids[total_pids] = fork();
        if (pids[total_pids] < 0) {
            perror("fork");
            continue;
        }

        if (pids[total_pids] == 0) {
            redirecionar_entrada(tarefa);
            redirecionar_saida(tarefa);
            execvp(tarefa->argumentos[0], tarefa->argumentos);
            perror(tarefa->argumentos[0]);
            exit(127);
        }

        total_pids++;
    }

    for (i = 0; i < total_pids; i++) {
        waitpid(pids[i], NULL, 0);
    }
}

void executar_pipe(char **partes, int quantidade) {
    Tarefa *lista[MAX_ARGS];
    pid_t pids[MAX_ARGS];
    int canos[MAX_ARGS][2];
    int total;
    int i;
    int j;

    if (quantidade < 4) {
        printf("erro: uso: run pipe <tarefa1> <tarefa2> [tarefa3...]\n");
        return;
    }

    total = quantidade - 2;
    for (i = 0; i < total; i++) {
        lista[i] = procurar_tarefa(partes[i + 2]);
        if (lista[i] == NULL) {
            printf("erro: tarefa nao encontrada: %s\n", partes[i + 2]);
            return;
        }
    }

    for (i = 0; i < total - 1; i++) {
        if (pipe(canos[i]) < 0) {
            perror("pipe");
            return;
        }
    }

    for (i = 0; i < total; i++) {
        pids[i] = fork();
        if (pids[i] < 0) {
            perror("fork");
            return;
        }

        if (pids[i] == 0) {
            if (i == 0) {
                redirecionar_entrada(lista[i]);
            } else {
                dup2(canos[i - 1][0], STDIN_FILENO);
            }

            if (i == total - 1) {
                redirecionar_saida(lista[i]);
            } else {
                dup2(canos[i][1], STDOUT_FILENO);
            }

            for (j = 0; j < total - 1; j++) {
                close(canos[j][0]);
                close(canos[j][1]);
            }

            execvp(lista[i]->argumentos[0], lista[i]->argumentos);
            perror(lista[i]->argumentos[0]);
            exit(127);
        }
    }

    for (i = 0; i < total - 1; i++) {
        close(canos[i][0]);
        close(canos[i][1]);
    }

    for (i = 0; i < total; i++) {
        waitpid(pids[i], NULL, 0);
    }
}

Job *procurar_job(int id) {
    int i;

    for (i = 0; i < total_jobs; i++) {
        if (jobs[i].id == id) {
            return &jobs[i];
        }
    }

    return NULL;
}

void atualizar_jobs() {
    int i;
    pid_t retorno;

    for (i = 0; i < total_jobs; i++) {
        if (jobs[i].rodando) {
            retorno = waitpid(jobs[i].pid, NULL, WNOHANG);
            if (retorno > 0) {
                jobs[i].rodando = 0;
            }
        }
    }
}

void iniciar_background(char **partes, int quantidade) {
    Tarefa *tarefa;
    pid_t pid;

    if (quantidade != 2) {
        printf("erro: uso: start <tarefa>\n");
        return;
    }

    if (total_jobs == MAX_JOBS) {
        printf("erro: limite de jobs atingido\n");
        return;
    }

    tarefa = procurar_tarefa(partes[1]);
    if (tarefa == NULL) {
        printf("erro: tarefa nao encontrada: %s\n", partes[1]);
        return;
    }

    pid = fork();
    if (pid < 0) {
        perror("fork");
        return;
    }

    if (pid == 0) {
        redirecionar_entrada(tarefa);
        redirecionar_saida(tarefa);
        execvp(tarefa->argumentos[0], tarefa->argumentos);
        perror(tarefa->argumentos[0]);
        exit(127);
    }

    jobs[total_jobs].id = proximo_job;
    jobs[total_jobs].pid = pid;
    jobs[total_jobs].rodando = 1;
    strncpy(jobs[total_jobs].nome_tarefa, tarefa->nome, sizeof(jobs[total_jobs].nome_tarefa) - 1);
    jobs[total_jobs].nome_tarefa[sizeof(jobs[total_jobs].nome_tarefa) - 1] = '\0';

    printf("[%d] %d\n", proximo_job, pid);

    total_jobs++;
    proximo_job++;
}

void listar_jobs() {
    int i;

    atualizar_jobs();

    for (i = 0; i < total_jobs; i++) {
        if (jobs[i].rodando) {
            printf("[%d] %d rodando %s\n", jobs[i].id, jobs[i].pid, jobs[i].nome_tarefa);
        } else {
            printf("[%d] %d finalizado %s\n", jobs[i].id, jobs[i].pid, jobs[i].nome_tarefa);
        }
    }
}

void esperar_job(char **partes, int quantidade) {
    Job *job;
    int id;

    if (quantidade != 2) {
        printf("erro: uso: wait <jobId>\n");
        return;
    }

    id = atoi(partes[1]);
    job = procurar_job(id);
    if (job == NULL) {
        printf("erro: job nao encontrado: %s\n", partes[1]);
        return;
    }

    if (!job->rodando) {
        printf("job %d ja finalizado\n", job->id);
        return;
    }

    if (waitpid(job->pid, NULL, 0) < 0) {
        perror("waitpid");
        return;
    }

    job->rodando = 0;
}

void alterar_diretorio(char **partes, int quantidade) {
    if (quantidade != 2) {
        printf("erro: uso: workdir <diretorio>\n");
        return;
    }

    if (chdir(partes[1]) != 0) {
        perror(partes[1]);
    }
}

int separar_linha(char *linha, char **partes) {
    int quantidade = 0;
    char *pedaco;

    pedaco = strtok(linha, " \t\r\n");
    while (pedaco != NULL && quantidade < MAX_ARGS - 1) {
        partes[quantidade++] = pedaco;
        pedaco = strtok(NULL, " \t\r\n");
    }

    partes[quantidade] = NULL;
    return quantidade;
}

int processar_linha(char *linha) {
    char *partes[MAX_ARGS];
    int quantidade;

    quantidade = separar_linha(linha, partes);
    if (quantidade == 0) {
        return 1;
    }

    if (strcmp(partes[0], "exit") == 0) {
        return 0;
    }

    if (strcmp(partes[0], "task") == 0) {
        salvar_tarefa(partes, quantidade);
    } else if (strcmp(partes[0], "start") == 0) {
        iniciar_background(partes, quantidade);
    } else if (strcmp(partes[0], "jobs") == 0) {
        listar_jobs();
    } else if (strcmp(partes[0], "wait") == 0) {
        esperar_job(partes, quantidade);
    } else if (strcmp(partes[0], "workdir") == 0) {
        alterar_diretorio(partes, quantidade);
    } else if (strcmp(partes[0], "input") == 0) {
        definir_entrada(partes, quantidade);
    } else if (strcmp(partes[0], "output") == 0) {
        definir_saida(partes, quantidade, 0);
    } else if (strcmp(partes[0], "append") == 0) {
        definir_saida(partes, quantidade, 1);
    } else if (strcmp(partes[0], "run") == 0) {
        if (quantidade >= 2 && strcmp(partes[1], "sequential") == 0) {
            executar_sequencial(partes, quantidade);
        } else if (quantidade >= 2 && strcmp(partes[1], "parallel") == 0) {
            executar_paralelo(partes, quantidade);
        } else if (quantidade >= 2 && strcmp(partes[1], "pipe") == 0) {
            executar_pipe(partes, quantidade);
        } else if (quantidade == 2) {
            executar_tarefa(partes[1]);
        } else {
            printf("erro: use: run <nome>, run sequential, run parallel ou run pipe\n");
        }
    } else {
        printf("erro: comando desconhecido: %s\n", partes[0]);
    }

    return 1;
}

int main(int argc, char **argv) {
    FILE *entrada = stdin;
    char linha[MAX_LINE];
    int modo_interativo = 1;
    int i;

    if (argc > 2) {
        printf("erro: uso: ./processflow [workflowFile]\n");
        return 1;
    }

    if (argc == 2) {
        entrada = fopen(argv[1], "r");
        modo_interativo = 0;
        if (entrada == NULL) {
            perror(argv[1]);
            return 1;
        }
    }

    while (1) {
        atualizar_jobs();

        if (modo_interativo) {
            printf("processflow> ");
            fflush(stdout);
        }

        if (fgets(linha, sizeof(linha), entrada) == NULL) {
            break;
        }

        if (!modo_interativo) {
            printf("%s", linha);
        }

        if (!processar_linha(linha)) {
            break;
        }
    }

    if (!modo_interativo) {
        fclose(entrada);
    }

    for (i = 0; i < total_tarefas; i++) {
        liberar_tarefa(&tarefas[i]);
    }

    return 0;
}
