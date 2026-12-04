#include <stdio.h>
#include <string.h>
#include "autenticacao.h"
#include "arquivos.h"

#define TAM_USUARIO 31
#define TAM_SENHA 65
#define TAM_HASH 17
#define TAM_ARMAZENADA 256

static char usuario_logado[TAM_USUARIO] = "";

static int usuario_valido(const char *usuario)
{
    size_t tamanho = strlen(usuario);

    if (tamanho < 3 || tamanho > 30)
        return 0;

    return strspn(usuario,
                  "abcdefghijklmnopqrstuvwxyz"
                  "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                  "0123456789_") == tamanho;
}

static int senha_valida(const char *senha)
{
    size_t tamanho = strlen(senha);

    if (tamanho < 4 || tamanho > 64)
        return 0;

    return strchr(senha, ';') == NULL;
}

static void transformar_senha(const char *usuario, const char *senha,
                              char hash[TAM_HASH])
{
    unsigned long long h = 14695981039346656037ULL;
    const char *p;

    for (p = usuario; *p != '\0'; p++) {
        h ^= (unsigned char)*p;
        h *= 1099511628211ULL;
    }

    h ^= (unsigned char)':';
    h *= 1099511628211ULL;

    for (p = senha; *p != '\0'; p++) {
        h ^= (unsigned char)*p;
        h *= 1099511628211ULL;
    }

    snprintf(hash, TAM_HASH, "%016llx", h);
}

static int ler_credenciais(const char *args, char usuario[], char senha[])
{
    const char *separadores = " \t\r\n\v\f";
    const char *inicio;
    size_t tamanho;

    if (args == NULL) {
        printf("Erro: informe usuario e senha.\n");
        return 0;
    }

    inicio = args + strspn(args, separadores);
    tamanho = strcspn(inicio, separadores);

    if (tamanho == 0 || tamanho >= TAM_USUARIO) {
        printf("Erro: usuario deve ter de 3 a 30 caracteres (letras, numeros ou _).\n");
        return 0;
    }

    memcpy(usuario, inicio, tamanho);
    usuario[tamanho] = '\0';

    inicio += tamanho;
    inicio += strspn(inicio, separadores);
    tamanho = strcspn(inicio, separadores);

    if (tamanho == 0 || tamanho >= TAM_SENHA) {
        printf("Erro: senha deve ter de 4 a 64 caracteres.\n");
        return 0;
    }

    memcpy(senha, inicio, tamanho);
    senha[tamanho] = '\0';

    if (inicio[tamanho + strspn(inicio + tamanho, separadores)] != '\0') {
        printf("Erro: argumentos demais (use: <usuario> <senha>).\n");
        return 0;
    }

    if (!usuario_valido(usuario)) {
        printf("Erro: usuario deve ter de 3 a 30 caracteres (letras, numeros ou _).\n");
        return 0;
    }

    if (!senha_valida(senha)) {
        printf("Erro: senha deve ter de 4 a 64 caracteres e nao pode conter ';'.\n");
        return 0;
    }

    return 1;
}

int comando_registrar(const char *args)
{
    char usuario[TAM_USUARIO];
    char senha[TAM_SENHA];
    char hash[TAM_HASH];

    if (!ler_credenciais(args, usuario, senha))
        return 1;

    transformar_senha(usuario, senha, hash);

    return salvar_usuario(usuario, hash) == 0 ? 0 : 1;
}

int comando_login(const char *args)
{
    char usuario[TAM_USUARIO];
    char senha[TAM_SENHA];
    char hash[TAM_HASH];
    char armazenada[TAM_ARMAZENADA];
    int resultado;

    if (usuario_logado[0] != '\0') {
        printf("Erro: ja existe uma sessao ativa (%s). Use logout primeiro.\n",
               usuario_logado);
        return 1;
    }

    if (!ler_credenciais(args, usuario, senha))
        return 1;

    resultado = buscar_usuario(usuario, armazenada, sizeof(armazenada));

    if (resultado == 2) {
        printf("Erro ao consultar usuarios.\n");
        return 1;
    }

    transformar_senha(usuario, senha, hash);

    if (resultado == 1 || strcmp(armazenada, hash) != 0) {
        printf("Erro: usuario ou senha incorretos.\n");
        return 1;
    }

    strcpy(usuario_logado, usuario);
    printf("Login realizado. Bem-vindo, %s!\n", usuario_logado);
    return 0;
}

int comando_logout(const char *args)
{
    if (args != NULL && args[0] != '\0') {
        printf("Erro: 'logout' nao aceita argumentos.\n");
        return 1;
    }

    if (usuario_logado[0] == '\0') {
        printf("Erro: nenhum usuario logado.\n");
        return 1;
    }

    printf("Ate logo, %s!\n", usuario_logado);
    usuario_logado[0] = '\0';
    return 0;
}

int comando_quem_sou(const char *args)
{
    if (args != NULL && args[0] != '\0') {
        printf("Erro: 'quem-sou' nao aceita argumentos.\n");
        return 1;
    }

    if (usuario_logado[0] == '\0') {
        printf("Nenhum usuario logado.\n");
        return 1;
    }

    printf("%s\n", usuario_logado);
    return 0;
}

int usuario_esta_logado(void)
{
    return usuario_logado[0] != '\0';
}
