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
    int i;

    if (texto == NULL || texto[0] == '\0') {
        return 0;
    }

    for (i = 0; texto[i] != '\0'; i++) {
        if (texto[i] < '0' || texto[i] > '9') {
            return 0;
        }

        numero = numero * 10 + (texto[i] - '0');

        if (numero > 25) {
            return 0;
        }
    }

    if (valor != NULL) {
        *valor = numero;
    }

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