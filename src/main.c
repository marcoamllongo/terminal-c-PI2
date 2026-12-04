#include <stdio.h>
#include <string.h>

#include "comandos.h"
#include "arquivos.h"
#include "cesar.h"
#include "chacha20.h"
#include "autenticacao.h"

int main(void)
{
    char entrada[1024];

    while (1)
    {
        printf("terminal> ");
        fflush(stdout);

        if (fgets(entrada, sizeof(entrada), stdin) == NULL)
            break;

        if (strchr(entrada, '\n') == NULL)
        {
            int caractere = getchar();

            if (caractere != '\n' && caractere != EOF)
            {
                while (caractere != '\n' && caractere != EOF)
                    caractere = getchar();

                printf("Erro: comando muito longo.\n");
                continue;
            }
        }

        entrada[strcspn(entrada, "\n")] = '\0';

        char *nome = entrada;

        while (*nome == ' ' || *nome == '\t')
            nome++;

        if (*nome == '\0')
            continue;

        char *args = nome;

        while (*args != '\0' && *args != ' ' && *args != '\t')
            args++;

        if (*args != '\0')
        {
            *args = '\0';
            args++;

            while (*args == ' ' || *args == '\t')
                args++;
        }

        if (strcmp(nome, "sair") == 0)
        {
            if (*args != '\0')
            {
                printf("Erro: 'sair' nao aceita argumentos.\n");
                continue;
            }

            printf("Encerrando terminal...\n");
            break;
        }
        else if (strcmp(nome, "ajuda") == 0)
        {
            comando_ajuda(args);
        }
        else if (strcmp(nome, "ec") == 0)
        {
            comando_ec(args);
        }
        else if (strcmp(nome, "criar") == 0)
        {
            comando_criar(args);
        }
        else if (strcmp(nome, "cat") == 0)
        {
            comando_cat(args);
        }
        else if (strcmp(nome, "cesar") == 0)
        {
            comando_cesar(args);
        }
        else if (strcmp(nome, "chacha20") == 0)
        {
            comando_chacha20(args);
        }
        else if (strcmp(nome, "registrar") == 0)
        {
            comando_registrar(args);
        }
        else if (strcmp(nome, "login") == 0)
        {
            comando_login(args);
        }
        else if (strcmp(nome, "logout") == 0)
        {
            comando_logout(args);
        }
        else if (strcmp(nome, "quem-sou") == 0)
        {
            comando_quem_sou(args);
        }
        else
        {
            printf("Erro: comando desconhecido.\n");
        }
    }

    return 0;
}
