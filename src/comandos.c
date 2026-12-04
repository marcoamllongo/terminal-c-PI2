#include "comandos.h"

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
     "ec <texto>", "ec ola mundo"},
    {"criar", "Cria um arquivo com o texto informado.",
     "criar <arquivo> <texto>", "criar msg.txt ola"},
    {"cat", "Mostra o conteudo de um arquivo.",
     "cat <arquivo>", "cat msg.txt"},
    {"cesar", "Cifra ou decifra texto ou arquivo com a cifra de Cesar.",
     "cesar cifrar -t <texto> <deslocamento>\n"
     "cesar cifrar -f <arquivo> <deslocamento>\n"
     "cesar decifrar -t <texto> <deslocamento>\n"
     "cesar decifrar -f <arquivo> <deslocamento>",
     "cesar cifrar -t ABC 3  -> DEF\n"
     "cesar decifrar -t DEF 3  -> ABC"},
    {"chacha20", "Cifra ou decifra texto ou arquivo com a cifra ChaCha20.",
     "chacha20 cifrar -t <chave_hex> <nonce_hex> <texto>\n"
     "chacha20 cifrar -f <chave_hex> <nonce_hex> <arquivo>\n"
     "chacha20 decifrar -t <chave_hex> <nonce_hex> <hexadecimal>\n"
     "chacha20 decifrar -f <chave_hex> <nonce_hex> <arquivo>\n"
     "Chave: 64 caracteres hexadecimais. Nonce: 24 caracteres hexadecimais.\n"
     "Com -f, a saida e gravada em <arquivo>.cifrado ou <arquivo>.decifrado.",
     "chacha20 cifrar -t 0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef 0123456789abcdef01234567 ola\n"
     "chacha20 decifrar -t 0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef 0123456789abcdef01234567 7bd71f"},
    {"registrar", "Cadastra um novo usuario.",
     "registrar <usuario> <senha>\n"
     "Usuario: 3 a 30 caracteres (letras, numeros ou _).\n"
     "Senha: 4 a 64 caracteres, sem espacos ou ponto e virgula.",
     "registrar demo teste123"},
    {"login", "Autentica um usuario e inicia uma sessao.",
     "login <usuario> <senha>", "login demo teste123"},
    {"logout", "Encerra a sessao do usuario autenticado.",
     "logout", "logout"},
    {"quem-sou", "Mostra o usuario autenticado na sessao atual.",
     "quem-sou", "quem-sou"}
};

static const size_t quantidade_comandos = sizeof(comandos) / sizeof(comandos[0]);

static int texto_vazio(const char *texto) {
    if (texto == NULL) return 1;
    while (*texto != '\0') {
        if (*texto != ' ' && *texto != '\t' && *texto != '\n' && *texto != '\r')
            return 0;
        texto++;
    }
    return 1;
}

int comando_ajuda(const char *args) {
    size_t i;
    size_t tamanho = 0;

    if (texto_vazio(args)) {
        puts("Comandos disponiveis:");
        for (i = 0; i < quantidade_comandos; i++)
            printf("  %-12s %s\n", comandos[i].nome, comandos[i].descricao);
        puts("Use 'ajuda <comando>' para ver a sintaxe e exemplos.");
        return 0;
    }

    while (*args == ' ' || *args == '\t')
        args++;

    while (args[tamanho] != '\0' && args[tamanho] != ' ' && args[tamanho] != '\t')
        tamanho++;

    for (i = 0; i < quantidade_comandos; i++) {
        if (strlen(comandos[i].nome) == tamanho &&
            strncmp(args, comandos[i].nome, tamanho) == 0) {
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

int comando_ec(const char *args) {
    if (texto_vazio(args)) {
        puts("Erro: falta informar o texto.");
        return 1;
    }

    puts(args);
    return 0;
}
