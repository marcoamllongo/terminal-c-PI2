#include <string.h>
#include "validacoes.h"

int nome_arquivo_valido(const char *nome)
{
    char normalizado[100];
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