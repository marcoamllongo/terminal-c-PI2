#include <stdio.h>
#include <string.h>
#include "arquivos.h"
#include "validacoes.h"

#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#endif

#define TAM_NOME 100
#define TAM_SENHA 256
#define TAM_LINHA 400

FILE *abrir_arquivo_exclusivo(const char *nome, int binario)
{
#ifdef _WIN32
    int fd = _open(nome, _O_WRONLY | _O_CREAT | _O_EXCL |
                   (binario ? _O_BINARY : _O_TEXT),
                   _S_IREAD | _S_IWRITE);

    if (fd == -1)
        return NULL;

    FILE *arquivo = _fdopen(fd, binario ? "wb" : "w");

    if (arquivo == NULL)
        _close(fd);

    return arquivo;
#else
    return fopen(nome, binario ? "wbx" : "wx");
#endif
}

static int ler_nome_arquivo(const char **args, char nome[])
{
    const char *inicio;
    size_t tamanho;

    if (*args == NULL)
        return 0;

    inicio = *args + strspn(*args, " \t");
    tamanho = strcspn(inicio, " \t");

    if (tamanho == 0 || tamanho >= TAM_NOME)
        return 0;

    memcpy(nome, inicio, tamanho);
    nome[tamanho] = '\0';
    *args = inicio + tamanho;
    *args += strspn(*args, " \t");

    return nome_arquivo_valido(nome);
}

int comando_criar(const char *args)
{
    FILE *arquivo;
    char nome[TAM_NOME];

    if (!ler_nome_arquivo(&args, nome)) {
        printf("Nome do arquivo invalido!\n");
        return 1;
    }

    if (args[0] == '\0' || strlen(args) > 999) {
        printf("Texto ausente ou muito longo!\n");
        return 1;
    }

    arquivo = abrir_arquivo_exclusivo(nome, 0);

    if (arquivo == NULL) {
        perror("Erro ao criar arquivo");
        return 1;
    }

    if (fprintf(arquivo, "%s", args) < 0) {
        printf("Erro ao gravar arquivo!\n");
        fclose(arquivo);
        return 1;
    }

    if (fclose(arquivo) != 0) {
        printf("Erro ao fechar arquivo!\n");
        return 1;
    }

    printf("Arquivo criado com sucesso!\n");
    return 0;
}

int comando_cat(const char *args)
{
    FILE *arquivo;
    char nome[TAM_NOME];
    char texto[1000];

    if (!ler_nome_arquivo(&args, nome) || args[0] != '\0') {
        printf("Nome do arquivo invalido!\n");
        return 1;
    }

    arquivo = fopen(nome, "r");

    if (arquivo == NULL) {
        printf("Arquivo nao encontrado!\n");
        return 1;
    }

    while (fgets(texto, sizeof(texto), arquivo) != NULL) {
        printf("%s", texto);
    }

    if (ferror(arquivo)) {
        printf("Erro ao ler arquivo!\n");
        fclose(arquivo);
        return 1;
    }

    if (fclose(arquivo) != 0) {
        printf("Erro ao fechar arquivo!\n");
        return 1;
    }

    printf("\n");
    return 0;
}

int buscar_usuario(const char *usuario, char *senha_armazenada, size_t tamanho)
{
    FILE *arquivo;
    char linha[TAM_LINHA];
    char nome[TAM_NOME];
    char senha[TAM_SENHA];

    if (usuario == NULL || senha_armazenada == NULL || tamanho == 0) {
        return 2;
    }

    senha_armazenada[0] = '\0';

    arquivo = fopen("usuarios.txt", "r");

    if (arquivo == NULL) {
        return 1;
    }

    while (fgets(linha, sizeof(linha), arquivo) != NULL) {

        if (sscanf(linha, "%99[^;];%255[^\n]", nome, senha) == 2) {

            if (strcmp(nome, usuario) == 0) {

                if (strlen(senha) >= tamanho) {
                    fclose(arquivo);
                    return 2;
                }

                strcpy(senha_armazenada, senha);
                fclose(arquivo);
                return 0;
            }
        }
    }

    if (ferror(arquivo)) {
        fclose(arquivo);
        return 2;
    }

    fclose(arquivo);
    return 1;
}

int salvar_usuario(const char *usuario, const char *senha_transformada)
{
    FILE *arquivo;
    char senha_existente[TAM_SENHA];
    int resultado;

    if (usuario == NULL || senha_transformada == NULL ||
        usuario[0] == '\0' || senha_transformada[0] == '\0') {
        printf("Usuario ou senha invalido!\n");
        return 1;
    }

    if (strchr(usuario, ';') != NULL ||
        strchr(usuario, '\n') != NULL ||
        strchr(senha_transformada, ';') != NULL ||
        strchr(senha_transformada, '\n') != NULL) {
        printf("Dados invalidos!\n");
        return 1;
    }

    resultado = buscar_usuario(usuario, senha_existente, sizeof(senha_existente));

    if (resultado == 0) {
        printf("Usuario ja cadastrado!\n");
        return 1;
    }

    if (resultado == 2) {
        printf("Erro ao consultar usuarios!\n");
        return 1;
    }

    arquivo = fopen("usuarios.txt", "a");

    if (arquivo == NULL) {
        printf("Erro ao abrir arquivo de usuarios!\n");
        return 1;
    }

    if (fprintf(arquivo, "%s;%s\n", usuario, senha_transformada) < 0) {
        printf("Erro ao salvar usuario!\n");
        fclose(arquivo);
        return 1;
    }

    if (fclose(arquivo) != 0) {
        printf("Erro ao fechar arquivo de usuarios!\n");
        return 1;
    }

    printf("Usuario salvo com sucesso!\n");
    return 0;
}