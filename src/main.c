#include <stdio.h>
#include <string.h>

#include "comandos.h"
#include "arquivos.h"
#include "cesar.h"
#include "chacha20.h"
#include "autenticacao.h"
#include "validacoes.h"

typedef struct {
    const char *nome;
    int (*executar)(const char *args);
    int requer_sessao;
} Comando;

static const Comando comandos[] = {
    {"ajuda", comando_ajuda, 0},
    {"ec", comando_ec, 1},
    {"criar", comando_criar, 1},
    {"cat", comando_cat, 1},
    {"cesar", comando_cesar, 1},
    {"chacha20", comando_chacha20, 1},
    {"registrar", comando_registrar, 0},
    {"login", comando_login, 0},
    {"logout", comando_logout, 0},
    {"quem-sou", comando_quem_sou, 0}
};

static void despachar_comando(const char *nome, const char *args)
{
    for (size_t i = 0; i < sizeof(comandos) / sizeof(comandos[0]); i++) {
        if (strcmp(nome, comandos[i].nome) == 0) {
            if (comandos[i].requer_sessao && !usuario_esta_logado()) {
                puts("Erro: sessao autenticada necessaria. Use login.");
                return;
            }

            comandos[i].executar(args);
            return;
        }
    }

    puts("Erro: comando desconhecido.");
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
            puts(leitura == -1 ? "Erro: comando muito longo." :
                                 "Erro: caractere nulo na entrada.");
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
                puts("Erro: 'sair' nao aceita argumentos.");
                continue;
            }

            puts("Encerrando terminal...");
            break;
        }

        despachar_comando(nome, args);
    }

    return 0;
}