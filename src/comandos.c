#include "comandos.h"
#include "validacoes.h"

#include <stdio.h>
#include <string.h>

typedef struct {
    const char *nome;
    const char *descricao;
    const char *sintaxe;
    const char *exemplo;
} Comando;

static const Comando comandos[] = {
    {"ajuda", "Lista os comandos ou mostra a ajuda de um comando.",
     "ajuda [comando]", "ajuda cesar"},
    {"sair", "Encerra o programa.",
     "sair", "sair"},
    {"ec", "Exibe um texto na tela.",
     "ec <texto> (aspas duplas opcionais)", "ec ola mundo"},
    {"criar", "Cria um arquivo com o texto informado.",
     "criar <arquivo> <texto>\n"
     "Nao sobrescreve arquivos existentes.", "criar msg.txt ola"},
    {"cat", "Mostra o conteudo de um arquivo.",
     "cat <arquivo>", "cat msg.txt"},
    {"cesar", "Cifra ou decifra texto ou arquivo com a cifra de Cesar.",
     "cesar cifrar -t <texto> <deslocamento>\n"
     "cesar cifrar -f <arquivo> <deslocamento>\n"
     "cesar decifrar -t <texto> <deslocamento>\n"
     "cesar decifrar -f <arquivo> <deslocamento>\n"
     "Deslocamento: de 0 a 25.\n"
     "Nomes: ate 81 caracteres para cifrar e 89 para decifrar.",
     "cesar cifrar -t ABC 3  -> DEF\n"
     "cesar decifrar -t DEF 3  -> ABC"},
    {"chacha20", "Cifra ou decifra texto ou arquivo com a cifra ChaCha20.",
     "chacha20 cifrar -t <chave_hex> <nonce_hex> <texto>\n"
     "chacha20 cifrar -f <chave_hex> <nonce_hex> <arquivo>\n"
     "chacha20 decifrar -t <chave_hex> <nonce_hex> <hexadecimal>\n"
     "chacha20 decifrar -f <chave_hex> <nonce_hex> <arquivo>\n"
     "Chave: 64 caracteres hexadecimais. Nonce: 24 caracteres hexadecimais.\n"
     "Com -f, a saida e gravada em <arquivo>.cifrado ou <arquivo>.decifrado.\n"
     "Nomes: ate 81 caracteres para cifrar e 89 para decifrar.\n"
     "Limites: 400 bytes de texto, 800 caracteres hexadecimais e 10 MiB por arquivo.\n"
     "Nao reutilize o nonce com a mesma chave em outra cifragem.",
     "chacha20 cifrar -t 0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef 0123456789abcdef01234567 ola\n"
     "chacha20 decifrar -t 0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef 0123456789abcdef01234567 7bd71f"},
    {"registrar", "Cadastra um novo usuario.",
     "registrar <usuario>\n"
     "Usuario: 3 a 30 caracteres (letras, numeros ou _).\n"
     "Senha: 4 a 64 caracteres, sem espacos, ponto e virgula ou caracteres de controle.\n"
     "O cadastro solicita a senha duas vezes.",
     "registrar demo"},
    {"login", "Autentica um usuario e inicia uma sessao.",
     "login <usuario>\n"
     "A senha sera solicitada.\n"
     "Nao e possivel entrar com outra sessao ativa: use logout antes.",
     "login demo"},
    {"logout", "Encerra a sessao do usuario autenticado.",
     "logout\n"
     "Nao aceita argumentos.", "logout"},
    {"quem-sou", "Mostra o usuario autenticado na sessao atual.",
     "quem-sou\n"
     "Nao aceita argumentos.", "quem-sou"}
};

static const size_t quantidade_comandos = sizeof(comandos) / sizeof(comandos[0]);

static int texto_vazio(const char *texto)
{
    return texto == NULL || texto[strspn(texto, " \t\n\r")] == '\0';
}

int comando_ajuda(const char *args)
{
    if (texto_vazio(args)) {
        puts("Comandos disponiveis:");
        for (size_t i = 0; i < quantidade_comandos; i++)
            printf("  %-12s %s\n", comandos[i].nome, comandos[i].descricao);
        puts("Use 'ajuda <comando>' para ver a sintaxe e exemplos.");
        puts("Login necessario: ec, criar, cat, cesar e chacha20.");
        return 0;
    }

    char nome[16];

    if (!ler_palavra(&args, nome, sizeof(nome)) ||
        args[strspn(args, " \t")] != '\0') {
        puts("Erro: informe somente um comando.");
        return 1;
    }

    for (size_t i = 0; i < quantidade_comandos; i++) {
        if (strcmp(nome, comandos[i].nome) == 0) {
            printf("%s\nSintaxe:\n%s\nExemplo(s):\n%s\n",
                   comandos[i].descricao,
                   comandos[i].sintaxe,
                   comandos[i].exemplo);
            return 0;
        }
    }

    puts("Erro: comando desconhecido.");
    return 1;
}

int comando_ec(const char *args)
{
    if (texto_vazio(args) || strcmp(args, "\"\"") == 0) {
        puts("Erro: falta informar o texto.");
        return 1;
    }

    size_t tamanho = strlen(args);

    if (args[0] == '"' && tamanho >= 2 && args[tamanho - 1] == '"')
        printf("%.*s\n", (int)(tamanho - 2), args + 1);
    else
        puts(args);

    return 0;
}