#include <stdio.h>
#include <string.h>
#include "validacoes.h"

int nome_arquivo_valido(const char *nome)
{
    char normalizado[LIMITE_NOME_ARQUIVO + 1];
    size_t tamanho, parte, i;

    if (nome == NULL)
        return 0;

    tamanho = strlen(nome);

    if (tamanho == 0 || tamanho >= sizeof(normalizado) ||
        nome[0] == '.' || nome[tamanho - 1] == '.' ||
        strspn(nome, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-") != tamanho)
        return 0;

    for (i = 0; i < tamanho; i++) {
        normalizado[i] = nome[i];

        if (normalizado[i] >= 'a' && normalizado[i] <= 'z')
            normalizado[i] -= 'a' - 'A';
    }

    normalizado[tamanho] = '\0';

    if (strcmp(normalizado, "USUARIOS.TXT") == 0)
        return 0;

    parte = strcspn(normalizado, ".");
    normalizado[parte] = '\0';

    if (strcmp(normalizado, "CON") == 0 ||
        strcmp(normalizado, "PRN") == 0 ||
        strcmp(normalizado, "AUX") == 0 ||
        strcmp(normalizado, "NUL") == 0 ||
        (parte == 4 && normalizado[3] >= '0' && normalizado[3] <= '9' &&
         (strncmp(normalizado, "COM", 3) == 0 ||
          strncmp(normalizado, "LPT", 3) == 0)))
        return 0;

    return 1;
}

int deslocamento_valido(const char *texto, int *valor)
{
    int numero = 0;

    if (texto == NULL || texto[0] == '\0')
        return 0;

    for (size_t i = 0; texto[i] != '\0'; i++) {
        if (texto[i] < '0' || texto[i] > '9')
            return 0;

        numero = numero * 10 + (texto[i] - '0');
        if (numero > 25)
            return 0;
    }

    if (valor != NULL)
        *valor = numero;

    return 1;
}

int tamanho_nome_cifra_valido(const char *nome, int decifrar)
{
    size_t sufixo = decifrar ? sizeof(".decifrado") - 1 :
                              sizeof(".cifrado.decifrado") - 1;

    return nome != NULL && strlen(nome) <= LIMITE_NOME_ARQUIVO - sufixo;
}

int usuario_valido(const char *usuario)
{
    if (usuario == NULL)
        return 0;

    size_t tamanho = strlen(usuario);

    return tamanho >= 3 && tamanho <= 30 &&
           strspn(usuario, "abcdefghijklmnopqrstuvwxyz"
                           "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                           "0123456789_") == tamanho;
}

int hash_usuario_valido(const char *hash)
{
    return hash != NULL && strlen(hash) == 16 &&
           strspn(hash, "0123456789abcdef") == 16;
}

int ler_linha_limitada(char entrada[], size_t limite)
{
    size_t tamanho = 0;
    int caractere, invalida = 0, longa = 0;

    while ((caractere = getchar()) != EOF && caractere != '\n') {
        if (caractere == '\0')
            invalida = 1;

        if (tamanho < limite + 1)
            entrada[tamanho++] = (char)caractere;
        else
            longa = 1;
    }

    if (ferror(stdin) || (caractere == EOF && tamanho == 0 && !longa))
        return 0;

    if (tamanho > 0 && entrada[tamanho - 1] == '\r')
        tamanho--;

    if (longa || tamanho > limite)
        return -1;

    if (invalida)
        return -2;

    entrada[tamanho] = '\0';
    return 1;
}

int ler_palavra(const char **cursor, char palavra[], size_t capacidade)
{
    if (!cursor || !*cursor || !palavra || !capacidade)
        return 0;

    const char *inicio = *cursor + strspn(*cursor, " \t");
    size_t tamanho = strcspn(inicio, " \t");

    if (!tamanho || tamanho >= capacidade)
        return 0;

    memcpy(palavra, inicio, tamanho);
    palavra[tamanho] = '\0';
    *cursor = inicio + tamanho;
    return 1;
}

int ler_acao_modo(const char **cursor, int *decifrar, int *arquivo)
{
    char acao[9], modo[3];

    if (!decifrar || !arquivo ||
        !ler_palavra(cursor, acao, sizeof(acao)) ||
        !ler_palavra(cursor, modo, sizeof(modo)))
        return 0;

    if ((strcmp(acao, "cifrar") && strcmp(acao, "decifrar")) ||
        (strcmp(modo, "-t") && strcmp(modo, "-f")))
        return 0;

    *decifrar = strcmp(acao, "decifrar") == 0;
    *arquivo = strcmp(modo, "-f") == 0;
    return 1;
}

char *aparar_texto(char *texto)
{
    if (!texto)
        return NULL;

    texto += strspn(texto, " \t");
    size_t tamanho = strlen(texto);

    while (tamanho && (texto[tamanho - 1] == ' ' || texto[tamanho - 1] == '\t'))
        texto[--tamanho] = '\0';

    return texto;
}

char *normalizar_texto(char *texto)
{
    texto = aparar_texto(texto);
    if (!texto)
        return NULL;

    size_t tamanho = strlen(texto);

    if (tamanho && (texto[0] == '"' || texto[tamanho - 1] == '"')) {
        if (tamanho < 2 || texto[0] != '"' || texto[tamanho - 1] != '"')
            return NULL;

        texto[tamanho - 1] = '\0';
        return texto + 1;
    }

    return texto;
}

int nome_saida_cifra(const char *nome, int decifrar, char *saida, size_t capacidade)
{
    if (!saida || !capacidade || !nome_arquivo_valido(nome) ||
        !tamanho_nome_cifra_valido(nome, decifrar))
        return 0;

    int n = snprintf(saida, capacidade, "%s%s", nome,
                     decifrar ? ".decifrado" : ".cifrado");

    return n >= 0 && (size_t)n < capacidade && nome_arquivo_valido(saida);
}