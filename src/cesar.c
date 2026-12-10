#include "cesar.h"
#include "validacoes.h"
#include "arquivos.h"

#include <stdio.h>
#include <errno.h>
#include <string.h>

static int erro(const char *mensagem)
{
    puts(mensagem);
    return 1;
}

static void cesar_bytes(unsigned char dados[], size_t tamanho, int desloc)
{
    for (size_t i = 0; i < tamanho; i++) {
        if (dados[i] >= 'A' && dados[i] <= 'Z')
            dados[i] = (unsigned char)('A' + (dados[i] - 'A' + desloc) % 26);
        else if (dados[i] >= 'a' && dados[i] <= 'z')
            dados[i] = (unsigned char)('a' + (dados[i] - 'a' + desloc) % 26);
    }
}

static int deslocamento_efetivo(int desloc, int decifrar)
{
    return decifrar ? (26 - desloc) % 26 : desloc;
}

void cesar_aplicar(char texto[], int desloc, int decifrar)
{
    if (!texto || desloc < 0 || desloc > 25)
        return;

    cesar_bytes((unsigned char *)texto, strlen(texto),
                deslocamento_efetivo(desloc, decifrar));
}

static int cesar_arquivo(const char *nome, int desloc, int decifrar)
{
    char nome_saida[CIFRA_TAM_NOME_SAIDA];

    if (nome_arquivo_valido(nome) && !tamanho_nome_cifra_valido(nome, decifrar))
        return erro("Erro: nome de arquivo longo demais.");

    if (!nome_saida_cifra(nome, decifrar, nome_saida, sizeof(nome_saida)))
        return erro("Erro: nome de arquivo invalido (ate 81 caracteres para cifrar e 89 para decifrar).");

    FILE *entrada = fopen(nome, "rb");

    if (entrada == NULL)
        return erro(errno == ENOENT ? "Erro: arquivo nao encontrado." :
                    "Erro: nao foi possivel abrir o arquivo de entrada.");

    FILE *saida = abrir_arquivo_exclusivo(nome_saida, 1);

    if (saida == NULL) {
        fclose(entrada);
        return erro("Erro: nao foi possivel criar a saida (verifique se ja existe).");
    }

    unsigned char bloco[CIFRA_TAM_BLOCO];
    size_t lidos, total = 0;
    int falha = 0;

    desloc = deslocamento_efetivo(desloc, decifrar);

    while ((lidos = fread(bloco, 1, sizeof(bloco), entrada)) > 0) {
        total += lidos;

        if (total > CIFRA_LIMITE_ARQUIVO) {
            puts("Erro: arquivo maior que 10 MiB.");
            falha = 1;
            break;
        }

        cesar_bytes(bloco, lidos, desloc);

        if (fwrite(bloco, 1, lidos, saida) != lidos) {
            falha = 1;
            break;
        }
    }

    if (ferror(entrada))
        falha = 1;
    if (fclose(entrada) != 0)
        falha = 1;
    if (fclose(saida) != 0)
        falha = 1;

    if (falha) {
        if (remove(nome_saida) != 0)
            puts("Aviso: nao foi possivel remover o arquivo parcial.");

        return erro("Erro: processamento do arquivo interrompido.");
    }

    printf("Arquivo gerado: %s\n", nome_saida);
    return 0;
}

int comando_cesar(const char *args)
{
    char resto[LIMITE_ENTRADA + 1], palavra[CIFRA_TAM_NOME_SAIDA];
    const char *cursor = args;
    int decifrar, arquivo, desloc;

    if (args == NULL || !ler_acao_modo(&cursor, &decifrar, &arquivo))
        return erro("Erro: use cesar cifrar|decifrar -t|-f <entrada> <deslocamento>");

    if (arquivo) {
        if (!ler_palavra(&cursor, palavra, sizeof(palavra)))
            return erro("Erro: nome de arquivo invalido.");

        if (!ler_palavra(&cursor, resto, sizeof(resto)) ||
            !deslocamento_valido(resto, &desloc))
            return erro("Erro: informe um deslocamento de 0 a 25.");

        if (cursor[strspn(cursor, " \t")] != '\0')
            return erro("Erro: use cesar cifrar|decifrar -f <arquivo> <deslocamento>");

        return cesar_arquivo(palavra, desloc, decifrar);
    }

    if (strlen(cursor) >= sizeof(resto))
        return erro("Erro: entrada longa demais.");

    strcpy(resto, cursor);

    char *texto = aparar_texto(resto);
    char *separador = strrchr(texto, ' ');
    char *tab = strrchr(texto, '\t');

    if (tab != NULL && (separador == NULL || tab > separador))
        separador = tab;

    if (separador == NULL || !deslocamento_valido(separador + 1, &desloc))
        return erro("Erro: informe um deslocamento de 0 a 25.");

    *separador = '\0';
    texto = normalizar_texto(texto);

    if (!texto)
        return erro("Erro: aspas invalidas.");

    size_t tamanho = strlen(texto);

    if (tamanho == 0 || tamanho > CESAR_LIMITE_TEXTO)
        return erro("Erro: o texto deve conter de 1 a 497 bytes.");

    cesar_aplicar(texto, desloc, decifrar);
    printf("%s\n", texto);
    return 0;
}