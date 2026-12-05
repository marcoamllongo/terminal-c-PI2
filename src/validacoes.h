#ifndef VALIDACOES_H
#define VALIDACOES_H

#include <stddef.h>

#define LIMITE_NOME_ARQUIVO 99

int ler_linha_limitada(char entrada[], size_t limite);
int deslocamento_valido(const char *texto, int *valor);
int nome_arquivo_valido(const char *nome);
int tamanho_nome_cifra_valido(const char *nome, int decifrar);
int usuario_valido(const char *usuario);
int hash_usuario_valido(const char *hash);

#endif