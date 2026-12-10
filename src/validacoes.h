#ifndef VALIDACOES_H
#define VALIDACOES_H

#include <stddef.h>

#define LIMITE_ENTRADA 1023
#define LIMITE_NOME_ARQUIVO 99
#define CIFRA_TAM_NOME_SAIDA (LIMITE_NOME_ARQUIVO + 1)
#define CIFRA_LIMITE_TEXTO 400
#define CESAR_LIMITE_TEXTO 497
#define CIFRA_TAM_BLOCO 4096
#define CIFRA_LIMITE_ARQUIVO (10u * 1024u * 1024u)

int ler_linha_limitada(char entrada[], size_t limite);
int deslocamento_valido(const char *texto, int *valor);
int nome_arquivo_valido(const char *nome);
int tamanho_nome_cifra_valido(const char *nome, int decifrar);
int usuario_valido(const char *usuario);
int hash_usuario_valido(const char *hash);

int ler_palavra(const char **cursor, char palavra[], size_t capacidade);
int ler_acao_modo(const char **cursor, int *decifrar, int *arquivo);
char *aparar_texto(char *texto);
char *normalizar_texto(char *texto);
int nome_saida_cifra(const char *nome, int decifrar, char *saida, size_t capacidade);

#endif