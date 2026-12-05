#include <stdio.h>
#include <string.h>

#include "comandos.h"
#include "arquivos.h"
#include "cesar.h"
#include "chacha20.h"
#include "autenticacao.h"
#include "validacoes.h"

#define LIMITE_ENTRADA 1023

typedef struct {
    const char *nome;
    int (*executar)(const char *args);
} Comando;

static const Comando comandos[] = {
    {"ajuda", comando_ajuda},
    {"ec", comando_ec},
    {"criar", comando_criar},
    {"cat", comando_cat},
    {"cesar", comando_cesar},
    {"chacha20", comando_chacha20},
    {"registrar", comando_registrar},
    {"login", comando_login},
    {"logout", comando_logout},
    {"quem-sou", comando_quem_sou}
};

static void despachar_comando(const char *nome, const char *args)
{
    for (size_t i = 0; i < sizeof(comandos) / sizeof(comandos[0]); i++) {
        if (strcmp(nome, comandos[i].nome) == 0) {
            comandos[i].executar(args);
            return;
        }
    }

    printf("Erro: comando desconhecido.\n");
}

int main(void)
{
    char entrada[LIMITE_ENTRADA + 2];

    while (1) {
        printf("terminal> ");
        fflush(stdout);

        int leitura = ler_linha_limitada(entrada, LIMITE_ENTRADA);

        if (leitura == 0)
            break;

        if (leitura < 0) {
            printf(leitura == -1 ? "Erro: comando muito longo.\n" :
                                   "Erro: caractere nulo na entrada.\n");
            continue;
        }

        char *nome = entrada + strspn(entrada, " \t");

        if (*nome == '\0')
            continue;

        char *args = nome + strcspn(nome, " \t");

        if (*args != '\0') {
            *args = '\0';
            args++;
            args += strspn(args, " \t");
        }

        if (strcmp(nome, "sair") == 0) {
            if (*args != '\0') {
                printf("Erro: 'sair' nao aceita argumentos.\n");
                continue;
            }

            printf("Encerrando terminal...\n");
            break;
        }

        despachar_comando(nome, args);
    }

    return 0;
}