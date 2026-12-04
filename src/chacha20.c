#include "chacha20.h"
#include "validacoes.h"
#include "arquivos.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>

typedef uint8_t u8;
typedef uint32_t u32;

#define LIMITE_TEXTO 400
#define LIMITE_ARQUIVO (10u * 1024u * 1024u)
#define LIMITE_NOME 99

static u32 rotacionar(u32 x, int n) {
    return (x << n) | (x >> (32 - n));
}

static void quarter_round(u32 v[], int a, int b, int c, int d) {
    v[a] = v[a] + v[b]; v[d] = v[d] ^ v[a]; v[d] = rotacionar(v[d], 16);
    v[c] = v[c] + v[d]; v[b] = v[b] ^ v[c]; v[b] = rotacionar(v[b], 12);
    v[a] = v[a] + v[b]; v[d] = v[d] ^ v[a]; v[d] = rotacionar(v[d], 8);
    v[c] = v[c] + v[d]; v[b] = v[b] ^ v[c]; v[b] = rotacionar(v[b], 7);
}

static u32 juntar_bytes(const u8 bytes[], int pos) {
    return (u32)bytes[pos]
         | ((u32)bytes[pos + 1] << 8)
         | ((u32)bytes[pos + 2] << 16)
         | ((u32)bytes[pos + 3] << 24);
}

static void montar(u32 estado[], const u8 chave[], u32 contador,
                   const u8 nonce[]) {
    estado[0] = 0x61707865;
    estado[1] = 0x3320646e;
    estado[2] = 0x79622d32;
    estado[3] = 0x6b206574;

    for (int i = 0; i < 8; i++)
        estado[4 + i] = juntar_bytes(chave, 4 * i);

    estado[12] = contador;

    for (int i = 0; i < 3; i++)
        estado[13 + i] = juntar_bytes(nonce, 4 * i);
}

static void gerar_bloco(const u32 estado[], u8 saida[]) {
    u32 x[16];
    memcpy(x, estado, sizeof x);

    for (int i = 0; i < 10; i++) {
        quarter_round(x, 0, 4, 8, 12);
        quarter_round(x, 1, 5, 9, 13);
        quarter_round(x, 2, 6, 10, 14);
        quarter_round(x, 3, 7, 11, 15);
        quarter_round(x, 0, 5, 10, 15);
        quarter_round(x, 1, 6, 11, 12);
        quarter_round(x, 2, 7, 8, 13);
        quarter_round(x, 3, 4, 9, 14);
    }

    for (int i = 0; i < 16; i++) {
        x[i] = x[i] + estado[i];
        saida[4 * i]     = x[i] & 0xff;
        saida[4 * i + 1] = (x[i] >> 8) & 0xff;
        saida[4 * i + 2] = (x[i] >> 16) & 0xff;
        saida[4 * i + 3] = (x[i] >> 24) & 0xff;
    }
}

static int chacha20(const u8 chave[], u32 contador, const u8 nonce[],
                    const u8 entrada[], u8 saida[], size_t tamanho) {
    u32 estado[16];
    u8 keystream[64];

    if (tamanho && (tamanho - 1) / 64 > UINT32_MAX - contador)
        return 1;

    montar(estado, chave, contador, nonce);

    for (size_t i = 0; i < tamanho; i++) {
        if (i % 64 == 0) {
            if (i != 0) estado[12]++;
            gerar_bloco(estado, keystream);
        }

        saida[i] = entrada[i] ^ keystream[i % 64];
    }
    return 0;
}

static int ler_palavra(const char **cursor, char destino[], size_t capacidade) {
    const char *inicio = *cursor + strspn(*cursor, " \t");
    size_t tamanho = strcspn(inicio, " \t");

    if (tamanho == 0 || tamanho >= capacidade) return 1;

    memcpy(destino, inicio, tamanho);
    destino[tamanho] = '\0';
    *cursor = inicio + tamanho;

    return 0;
}

static int hex_para_bytes(const char *hex, u8 destino[], size_t tamanho) {
    if (strlen(hex) != 2 * tamanho ||
        strspn(hex, "0123456789abcdefABCDEF") != 2 * tamanho)
        return 1;

    for (size_t i = 0; i < tamanho; i++) {
        unsigned int byte;
        if (sscanf(hex + 2 * i, "%2x", &byte) != 1) return 1;
        destino[i] = (u8)byte;
    }
    return 0;
}

static int erro(const char *mensagem) {
    puts(mensagem);
    return 1;
}

static int nome_chacha_valido(const char *nome) {
    size_t n = strlen(nome);

    if (!nome_arquivo_valido(nome) || n > LIMITE_NOME ||
        nome[0] == '.' || nome[n - 1] == '.' ||
        strspn(nome, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-") != n)
        return 0;

    size_t parte = strcspn(nome, ".");

    if (parte == 3 || parte == 4) {
        char base[5] = {0};

        for (size_t i = 0; i < parte; i++)
            base[i] = (char)toupper((unsigned char)nome[i]);

        if (!strcmp(base, "CON") || !strcmp(base, "PRN") ||
            !strcmp(base, "AUX") || !strcmp(base, "NUL") ||
            (parte == 4 && isdigit((unsigned char)base[3]) &&
             (!strncmp(base, "COM", 3) || !strncmp(base, "LPT", 3))))
            return 0;
    }

    return 1;
}

static int chacha20_texto(const char *dados, int decifrar,
                          const u8 chave[], const u8 nonce[]) {
    u8 entrada[LIMITE_TEXTO], saida[LIMITE_TEXTO];
    size_t tamanho = strlen(dados);

    if (decifrar) {
        if (!tamanho || tamanho > 2 * LIMITE_TEXTO || tamanho % 2 != 0 ||
            hex_para_bytes(dados, entrada, tamanho / 2))
            return erro("Erro: informe hexadecimal valido (ate 800 caracteres).");

        tamanho /= 2;
    } else {
        if (!tamanho || tamanho > LIMITE_TEXTO)
            return erro("Erro: o texto deve conter de 1 a 400 bytes.");

        memcpy(entrada, dados, tamanho);
    }

    if (chacha20(chave, 1, nonce, entrada, saida, tamanho))
        return erro("Erro: limite do contador atingido.");

    if (!decifrar)
        puts("Aviso: nao reutilize o nonce com a mesma chave em outra cifragem.");

    for (size_t i = 0; i < tamanho; i++) {
        if (!decifrar)
            printf("%02x", (unsigned int)saida[i]);
        else if (saida[i] == '\\')
            printf("\\\\");
        else if (saida[i] >= 32 && saida[i] <= 126)
            putchar(saida[i]);
        else
            printf("\\x%02x", (unsigned int)saida[i]);
    }

    putchar('\n');
    return 0;
}

static int chacha20_arquivo(const char *nome, int decifrar,
                            const u8 chave[], const u8 nonce[]) {
    if (!nome_chacha_valido(nome))
        return erro("Erro: nome de arquivo invalido.");

    if (!decifrar && strlen(nome) > LIMITE_NOME - strlen(".cifrado"))
        return erro("Erro: nome de arquivo longo demais para cifrar.");

    FILE *entrada = fopen(nome, "rb");

    if (!entrada)
        return erro("Erro: nao foi possivel abrir o arquivo de entrada.");

    char nome_saida[LIMITE_NOME + sizeof(".decifrado")];

    snprintf(nome_saida, sizeof nome_saida, "%s%s", nome,
             decifrar ? ".decifrado" : ".cifrado");

    FILE *saida = abrir_arquivo_exclusivo(nome_saida, 1);

    if (!saida) {
        fclose(entrada);
        return erro("Erro: nao foi possivel criar a saida (verifique se ja existe).");
    }

    u8 bloco[64], resultado[64];
    u32 contador = 1;
    size_t lidos, total = 0;
    int falha = 0;

    while ((lidos = fread(bloco, 1, sizeof bloco, entrada)) > 0) {
        total += lidos;

        if (total > LIMITE_ARQUIVO) {
            puts("Erro: arquivo maior que 10 MiB.");
            falha = 1;
            break;
        }

        if (chacha20(chave, contador++, nonce, bloco, resultado, lidos) ||
            fwrite(resultado, 1, lidos, saida) != lidos) {
            falha = 1;
            break;
        }
    }

    if (ferror(entrada)) falha = 1;
    if (fclose(entrada) != 0) falha = 1;
    if (fclose(saida) != 0) falha = 1;

    if (falha) {
        if (remove(nome_saida) != 0)
            puts("Aviso: nao foi possivel remover o arquivo parcial.");

        return erro("Erro: processamento do arquivo interrompido.");
    }

    if (!decifrar)
        puts("Aviso: nao reutilize o nonce com a mesma chave em outra cifragem.");

    printf("Arquivo gerado: %s\n", nome_saida);
    return 0;
}

int comando_chacha20(const char *args) {
    char acao[9], modo[3], chave_hex[65], nonce_hex[25], nome[LIMITE_NOME + 1];
    u8 chave[32], nonce[12];
    const char *cursor = args;

    if (!args || ler_palavra(&cursor, acao, sizeof acao) ||
        ler_palavra(&cursor, modo, sizeof modo))
        return erro("Erro: use chacha20 cifrar|decifrar -t|-f <chave_hex> <nonce_hex> <dados>");

    if ((strcmp(acao, "cifrar") && strcmp(acao, "decifrar")) ||
        (strcmp(modo, "-t") && strcmp(modo, "-f")))
        return erro("Erro: acao ou modo invalido.");

    if (ler_palavra(&cursor, chave_hex, sizeof chave_hex) ||
        hex_para_bytes(chave_hex, chave, sizeof chave))
        return erro("Erro: a chave deve conter exatamente 64 caracteres hexadecimais.");

    if (ler_palavra(&cursor, nonce_hex, sizeof nonce_hex) ||
        hex_para_bytes(nonce_hex, nonce, sizeof nonce))
        return erro("Erro: o nonce deve conter exatamente 24 caracteres hexadecimais.");

    int decifrar = strcmp(acao, "decifrar") == 0;
    cursor += strspn(cursor, " \t");

    if (!strcmp(modo, "-t"))
        return chacha20_texto(cursor, decifrar, chave, nonce);

    if (ler_palavra(&cursor, nome, sizeof nome) ||
        cursor[strspn(cursor, " \t")] != '\0')
        return erro("Erro: informe somente um nome de arquivo.");

    return chacha20_arquivo(nome, decifrar, chave, nonce);
}