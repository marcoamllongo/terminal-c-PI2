#include <stdio.h>
#include <string.h>
#include <errno.h>

#include "arquivos.h"
#include "validacoes.h"

#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#endif

#define TAM_NOME 100
#define TAM_USUARIO 31
#define TAM_SENHA 17
#define TAM_LINHA (TAM_USUARIO + TAM_SENHA + 2)

FILE *abrir_arquivo_exclusivo(const char *nome, int binario)
{
#ifdef _WIN32
    int fd = _open(nome, _O_WRONLY | _O_CREAT | _O_EXCL |
                   (binario ? _O_BINARY : _O_TEXT),
                   _S_IREAD | _S_IWRITE);

    if (fd == -1)
        return NULL;

    FILE *arquivo = _fdopen(fd, binario ? "wb" : "w");

    if (arquivo == NULL) {
        int erro = errno;
        _close(fd);
        remove(nome);
        errno = erro;
    }

    return arquivo;
#else
    return fopen(nome, binario ? "wbx" : "wx");
#endif
}

static int ler_nome_arquivo(const char **args, char nome[])
{
    const char *inicio;
    size_t tamanho;

    if (args == NULL || *args == NULL)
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

    int falha = fputs(args, arquivo) == EOF;
    if (fclose(arquivo) != 0)
        falha = 1;

    if (falha) {
        printf("Erro ao gravar arquivo!\n");
        if (remove(nome) != 0)
            printf("Aviso: nao foi possivel remover o arquivo parcial!\n");
        return 1;
    }

    printf("Arquivo criado com sucesso!\n");
    return 0;
}

int comando_cat(const char *args)
{
    char nome[TAM_NOME];
    int caractere, falha = 0;

    if (!ler_nome_arquivo(&args, nome) || args[0] != '\0') {
        printf("Nome do arquivo invalido!\n");
        return 1;
    }

    FILE *arquivo = fopen(nome, "rb");
    if (arquivo == NULL) {
        if (errno == ENOENT)
            printf("Arquivo nao encontrado!\n");
        else
            perror("Erro ao abrir arquivo");
        return 1;
    }

    while ((caractere = fgetc(arquivo)) != EOF) {
        if (caractere == '\r') {
            int proximo = fgetc(arquivo);
            if (proximo == '\n')
                caractere = proximo;
            else if (proximo != EOF)
                ungetc(proximo, arquivo);
        }

        int resultado;
        if ((caractere < 32 && caractere != '\n' && caractere != '\t') ||
            caractere == 127)
            resultado = printf("\\x%02x", (unsigned int)caractere);
        else
            resultado = putchar(caractere);

        if (resultado < 0) {
            falha = 1;
            break;
        }
    }

    if (ferror(arquivo))
        falha = 1;
    if (fclose(arquivo) != 0)
        falha = 1;

    if (falha) {
        printf("\nErro ao ler ou exibir arquivo!\n");
        return 1;
    }

    return putchar('\n') == EOF ? 1 : 0;
}

static int usuario_registro_valido(const char *usuario)
{
    if (usuario == NULL)
        return 0;

    size_t tamanho = strlen(usuario);
    return tamanho >= 3 && tamanho < TAM_USUARIO &&
           strspn(usuario, "abcdefghijklmnopqrstuvwxyz"
                           "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                           "0123456789_") == tamanho;
}

static int hash_registro_valido(const char *hash)
{
    return hash != NULL && strlen(hash) == TAM_SENHA - 1 &&
           strspn(hash, "0123456789abcdef") == TAM_SENHA - 1;
}

static int validar_registro(char linha[], char **senha)
{
    char *fim = strchr(linha, '\n');
    char *separador = strchr(linha, ';');

    if (fim == NULL || separador == NULL)
        return 0;

    if (fim > linha && fim[-1] == '\r')
        fim--;

    *fim = '\0';
    *separador = '\0';
    *senha = separador + 1;

    return usuario_registro_valido(linha) && hash_registro_valido(*senha);
}

int buscar_usuario(const char *usuario,
                   char *senha_armazenada, size_t tamanho)
{
    char linha[TAM_LINHA];
    int encontrado = 0, falha = 0;

    if (!usuario_registro_valido(usuario) ||
        senha_armazenada == NULL || tamanho == 0)
        return 2;

    senha_armazenada[0] = '\0';
    FILE *arquivo = fopen("usuarios.txt", "rb");
    if (arquivo == NULL)
        return errno == ENOENT ? 1 : 2;

    while (fgets(linha, sizeof(linha), arquivo) != NULL) {
        char *senha;

        if (!validar_registro(linha, &senha)) {
            falha = 1;
            break;
        }

        if (strcmp(linha, usuario) == 0) {
            if (encontrado || strlen(senha) >= tamanho) {
                falha = 1;
                break;
            }

            strcpy(senha_armazenada, senha);
            encontrado = 1;
        }
    }

    if (ferror(arquivo))
        falha = 1;
    if (fclose(arquivo) != 0)
        falha = 1;

    if (falha) {
        senha_armazenada[0] = '\0';
        return 2;
    }

    return encontrado ? 0 : 1;
}

int salvar_usuario(const char *usuario,
                   const char *senha_transformada)
{
    FILE *arquivo;
    char senha_existente[TAM_SENHA];
    int resultado;

    if (!usuario_registro_valido(usuario) ||
        !hash_registro_valido(senha_transformada)) {
        printf("Dados invalidos!\n");
        return 1;
    }

    resultado = buscar_usuario(usuario, senha_existente,
                               sizeof(senha_existente));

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

    int falha = fprintf(arquivo, "%s;%s\n", usuario, senha_transformada) < 0;
    if (fclose(arquivo) != 0)
        falha = 1;

    if (falha) {
        printf("Erro ao salvar usuario!\n");
        return 1;
    }

    printf("Usuario salvo com sucesso!\n");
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