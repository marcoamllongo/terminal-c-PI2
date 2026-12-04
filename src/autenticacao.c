#include <stdio.h>
#include <string.h>
#include <time.h>
#include "autenticacao.h"
#include "arquivos.h"

#ifdef _WIN32
#include <conio.h>
#include <io.h>
#define ENTRADA_E_TERMINAL() _isatty(_fileno(stdin))
#else
#include <termios.h>
#include <unistd.h>
#define ENTRADA_E_TERMINAL() isatty(STDIN_FILENO)
#endif

#define TAM_USUARIO 31
#define SENHA_MAX 64
#define TAM_SENHA (SENHA_MAX + 2)
#define TAM_HASH 17
#define MAX_TENTATIVAS 3
#define SEGUNDOS_BLOQUEIO 30

static char usuario_logado[TAM_USUARIO] = "";
static int tentativas_falhas;
static time_t bloqueado_desde;

static void apagar_memoria(void *dados, size_t tamanho)
{
    volatile unsigned char *p = dados;
    while (tamanho--)
        *p++ = 0;
}

static int ler_usuario(const char *args, char usuario[])
{
    const char *separadores = " \t\r\n\v\f";

    if (args == NULL)
        args = "";

    args += strspn(args, separadores);
    size_t tamanho = strcspn(args, separadores);

    if (tamanho < 3 || tamanho >= TAM_USUARIO ||
        strspn(args, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_") != tamanho ||
        args[tamanho + strspn(args + tamanho, separadores)] != '\0') {
        printf("Erro: informe somente o usuario (3 a 30 letras, numeros ou _).\n");
        return 0;
    }

    memcpy(usuario, args, tamanho);
    usuario[tamanho] = '\0';
    return 1;
}

static int ler_caractere(int interativa)
{
#ifdef _WIN32
    if (interativa) {
        int c = _getch();

        while (c == 0 || c == 0xE0) {
            _getch();
            c = _getch();
        }

        return c;
    }
#else
    (void)interativa;
#endif
    return getchar();
}

static int ler_senha(const char *mensagem, char senha[])
{
    int interativa = ENTRADA_E_TERMINAL();
    int c, cancelada = 0, invalida = 0;
    size_t tamanho = 0, excedente = 0;

#ifndef _WIN32
    struct termios antigo, novo;

    if (interativa) {
        if (tcgetattr(STDIN_FILENO, &antigo) != 0) {
            printf("Erro ao configurar a leitura da senha.\n");
            return 0;
        }

        novo = antigo;
        novo.c_lflag &= ~(ECHO | ICANON | ISIG | IEXTEN);
        novo.c_iflag &= ~(IXON | ICRNL | INLCR | IGNCR);
        novo.c_cc[VMIN] = 1;
        novo.c_cc[VTIME] = 0;

        if (tcsetattr(STDIN_FILENO, TCSANOW, &novo) != 0) {
            printf("Erro ao configurar a leitura da senha.\n");
            return 0;
        }
    }
#endif

    printf("%s", mensagem);
    fflush(stdout);

    while ((c = ler_caractere(interativa)) != EOF) {
        if (c == '\n' || (interativa && c == '\r'))
            break;

        if (interativa && (c == 3 || c == 4 || c == 26)) {
            cancelada = 1;
            break;
        }

        if (interativa && (c == '\b' || c == 127)) {
            if (excedente > 0)
                excedente--;
            else if (tamanho > 0)
                senha[--tamanho] = '\0';
            else
                continue;

            printf("\b \b");
            fflush(stdout);
            continue;
        }

        if (c == '\0')
            invalida = 1;

        if (tamanho < SENHA_MAX + 1)
            senha[tamanho++] = (char)c;
        else if (excedente < (size_t)-1)
            excedente++;

        if (interativa) {
            putchar('*');
            fflush(stdout);
        }
    }

#ifndef _WIN32
    if (interativa && tcsetattr(STDIN_FILENO, TCSANOW, &antigo) != 0) {
        printf("\nErro ao restaurar o terminal.\n");
        apagar_memoria(senha, TAM_SENHA);
        return 0;
    }
#endif

    printf("\n");

    if (!interativa && c == '\n' && excedente == 0 &&
        tamanho > 0 && senha[tamanho - 1] == '\r')
        tamanho--;

    if (cancelada || ferror(stdin) || c == EOF ||
        invalida || excedente > 0 || tamanho < 4 || tamanho > SENHA_MAX)
        goto erro;

    for (size_t i = 0; i < tamanho; i++) {
        unsigned char caractere = (unsigned char)senha[i];
        if (caractere <= ' ' || caractere > '~' || caractere == ';')
            goto erro;
    }

    senha[tamanho] = '\0';
    return 1;

erro:
    apagar_memoria(senha, TAM_SENHA);
    printf("Erro: senha invalida (4 a 64 caracteres ASCII visiveis, sem ';').\n");
    return 0;
}

static void transformar_senha(const char *usuario, const char *senha,
                              char hash[])
{
    unsigned long long h = 14695981039346656037ULL;

    for (const char *p = usuario; *p != '\0'; p++) {
        h ^= (unsigned char)*p;
        h *= 1099511628211ULL;
    }

    h ^= (unsigned char)':';
    h *= 1099511628211ULL;

    for (const char *p = senha; *p != '\0'; p++) {
        h ^= (unsigned char)*p;
        h *= 1099511628211ULL;
    }

    snprintf(hash, TAM_HASH, "%016llx", h);
}

static int hashes_iguais(const char *a, const char *b)
{
    unsigned char diferenca = 0;

    if (strlen(a) != TAM_HASH - 1 || strlen(b) != TAM_HASH - 1)
        return 0;

    for (size_t i = 0; i < TAM_HASH - 1; i++)
        diferenca |= (unsigned char)(a[i] ^ b[i]);

    return diferenca == 0;
}

int comando_registrar(const char *args)
{
    char usuario[TAM_USUARIO], senha[TAM_SENHA];
    char confirmacao[TAM_SENHA], hash[TAM_HASH];
    int ok = 0;

    if (!ler_usuario(args, usuario))
        return 1;

    int resultado = buscar_usuario(usuario, hash, sizeof(hash));

    if (resultado == 0 || resultado == 2) {
        printf(resultado == 0 ? "Erro: usuario ja cadastrado.\n" :
                                "Erro ao consultar usuarios.\n");
        goto fim;
    }

    if (!ler_senha("Senha: ", senha))
        goto fim;

    if (strcmp(usuario, senha) == 0) {
        printf("Erro: a senha nao pode ser igual ao usuario.\n");
        goto fim;
    }

    if (!ler_senha("Confirme a senha: ", confirmacao))
        goto fim;

    if (strcmp(senha, confirmacao) != 0) {
        printf("Erro: senhas diferentes.\n");
        goto fim;
    }

    transformar_senha(usuario, senha, hash);
    ok = salvar_usuario(usuario, hash) == 0;

fim:
    apagar_memoria(senha, sizeof(senha));
    apagar_memoria(confirmacao, sizeof(confirmacao));
    apagar_memoria(hash, sizeof(hash));
    return ok ? 0 : 1;
}

int comando_login(const char *args)
{
    char usuario[TAM_USUARIO], senha[TAM_SENHA];
    char hash[TAM_HASH], armazenada[TAM_HASH];
    int ok = 0;

    if (usuario_logado[0] != '\0') {
        printf("Erro: ja existe uma sessao ativa (%s). Use logout primeiro.\n",
               usuario_logado);
        return 1;
    }

    time_t agora = time(NULL);

    if (agora == (time_t)-1) {
        printf("Erro ao consultar o horario.\n");
        return 1;
    }

    if (tentativas_falhas >= MAX_TENTATIVAS) {
        if (difftime(agora, bloqueado_desde) < SEGUNDOS_BLOQUEIO) {
            printf("Erro: muitas tentativas erradas. Aguarde o desbloqueio.\n");
            return 1;
        }
        tentativas_falhas = 0;
    }

    if (!ler_usuario(args, usuario) || !ler_senha("Senha: ", senha))
        goto fim;

    int resultado = buscar_usuario(usuario, armazenada, sizeof(armazenada));

    if (resultado == 2) {
        printf("Erro ao consultar usuarios.\n");
        goto fim;
    }

    transformar_senha(usuario, senha, hash);

    if (resultado != 0 || !hashes_iguais(armazenada, hash)) {
        tentativas_falhas++;
        printf("Erro: usuario ou senha incorretos.\n");

        if (tentativas_falhas >= MAX_TENTATIVAS) {
            bloqueado_desde = time(NULL);
            if (bloqueado_desde == (time_t)-1)
                bloqueado_desde = agora;
            printf("Login bloqueado por %d segundos.\n", SEGUNDOS_BLOQUEIO);
        }
        goto fim;
    }

    tentativas_falhas = 0;
    strcpy(usuario_logado, usuario);
    printf("Login realizado. Bem-vindo, %s!\n", usuario_logado);
    ok = 1;

fim:
    apagar_memoria(senha, sizeof(senha));
    apagar_memoria(hash, sizeof(hash));
    apagar_memoria(armazenada, sizeof(armazenada));
    return ok ? 0 : 1;
}

static int sem_argumentos(const char *args, const char *comando)
{
    if (args == NULL || args[strspn(args, " \t\r\n\v\f")] == '\0')
        return 1;

    printf("Erro: '%s' nao aceita argumentos.\n", comando);
    return 0;
}

int comando_logout(const char *args)
{
    if (!sem_argumentos(args, "logout"))
        return 1;

    if (!usuario_esta_logado()) {
        printf("Erro: nenhum usuario logado.\n");
        return 1;
    }

    printf("Ate logo, %s!\n", usuario_logado);
    apagar_memoria(usuario_logado, sizeof(usuario_logado));
    return 0;
}

int comando_quem_sou(const char *args)
{
    if (!sem_argumentos(args, "quem-sou"))
        return 1;

    if (!usuario_esta_logado()) {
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
