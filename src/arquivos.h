#ifndef ARQUIVOS_H
#define ARQUIVOS_H

#include <stddef.h>
#include <stdio.h>

FILE *abrir_arquivo_exclusivo(const char *nome, int binario);

int comando_criar(const char *args);
int comando_cat(const char *args);

int salvar_usuario(const char *usuario, const char *senha_transformada);

int buscar_usuario(const char *usuario, char *senha_armazenada, size_t tamanho);

#endif