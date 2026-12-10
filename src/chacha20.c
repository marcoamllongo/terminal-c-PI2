#include "chacha20.h"
#include "validacoes.h"
#include "arquivos.h"
#include <stdio.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>

typedef uint8_t u8;
typedef uint32_t u32;

static void limpar(void *dados, size_t tamanho)
{
    volatile u8 *p = dados;
    while (tamanho--)
        *p++ = 0;
}

static u32 rotacionar(u32 x, int n)
{
    return (x << n) | (x >> (32 - n));
}

static void quarter_round(u32 v[], int a, int b, int c, int d)
{
    v[a] = v[a] + v[b]; v[d] = v[d] ^ v[a]; v[d] = rotacionar(v[d], 16);
    v[c] = v[c] + v[d]; v[b] = v[b] ^ v[c]; v[b] = rotacionar(v[b], 12);
    v[a] = v[a] + v[b]; v[d] = v[d] ^ v[a]; v[d] = rotacionar(v[d], 8);
    v[c] = v[c] + v[d]; v[b] = v[b] ^ v[c]; v[b] = rotacionar(v[b], 7);
}

static u32 juntar_bytes(const u8 bytes[], int pos)
{
    return (u32)bytes[pos]
         | ((u32)bytes[pos + 1] << 8)
         | ((u32)bytes[pos + 2] << 16)
         | ((u32)bytes[pos + 3] << 24);
}

static void montar(u32 estado[], const u8 chave[], u32 contador,
                   const u8 nonce[])
{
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

static void gerar_bloco(const u32 estado[], u8 saida[])
{
    u32 x[16];
    memcpy(x, estado, sizeof(x));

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
    limpar(x, sizeof(x));
}

static int chacha20(const u8 chave[], u32 contador, const u8 nonce[],
                    const u8 entrada[], u8 saida[], size_t tamanho)
{
    u32 estado[16];
    u8 keystream[64];

    if (tamanho && (tamanho - 1) / 64 > UINT32_MAX - contador)
        return 1;

    montar(estado, chave, contador, nonce);

    for (size_t i = 0; i < tamanho; i++) {
        if (i % 64 == 0) {
            if (i != 0)
                estado[12]++;
            gerar_bloco(estado, keystream);
        }

        saida[i] = entrada[i] ^ keystream[i % 64];
    }
    limpar(estado, sizeof(estado));
    limpar(keystream, sizeof(keystream));
    return 0;
}

static int hex_para_bytes(const char *hex, u8 destino[], size_t tamanho)
{
    if (strlen(hex) != 2 * tamanho ||
        strspn(hex, "0123456789abcdefABCDEF") != 2 * tamanho)
        return 1;

    for (size_t i = 0; i < tamanho; i++) {
        unsigned int byte;
        if (sscanf(hex + 2 * i, "%2x", &byte) != 1)
            return 1;
        destino[i] = (u8)byte;
    }
    return 0;
}

static int erro(const char *mensagem)
{
    puts(mensagem);
    return 1;
}

static int chacha20_texto(const char *dados, int decifrar,
                          const u8 chave[], const u8 nonce[])
{
    char copia[LIMITE_ENTRADA + 1];
    u8 entrada[CIFRA_LIMITE_TEXTO], saida[CIFRA_LIMITE_TEXTO];
    int resultado = 0;

    if (strlen(dados) >= sizeof(copia))
        return erro("Erro: entrada longa demais.");

    strcpy(copia, dados);
    char *texto = normalizar_texto(copia);
    if (!texto) {
        resultado = erro("Erro: aspas invalidas.");
        goto fim;
    }

    size_t tamanho = strlen(texto);

    if (decifrar) {
        if (!tamanho || tamanho > 2 * CIFRA_LIMITE_TEXTO || tamanho % 2 != 0 ||
            hex_para_bytes(texto, entrada, tamanho / 2)) {
            resultado = erro("Erro: informe hexadecimal valido (ate 800 caracteres).");
            goto fim;
        }

        tamanho /= 2;
    } else {
        if (!tamanho || tamanho > CIFRA_LIMITE_TEXTO) {
            resultado = erro("Erro: o texto deve conter de 1 a 400 bytes.");
            goto fim;
        }

        memcpy(entrada, texto, tamanho);
    }

    if (chacha20(chave, 1, nonce, entrada, saida, tamanho)) {
        resultado = erro("Erro: limite do contador atingido.");
    } else {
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
    }

fim:
    limpar(copia, sizeof(copia));
    limpar(entrada, sizeof(entrada));
    limpar(saida, sizeof(saida));
    return resultado;
}

static int chacha20_arquivo(const char *nome, int decifrar,
                            const u8 chave[], const u8 nonce[])
{
    char nome_saida[CIFRA_TAM_NOME_SAIDA];

    if (nome_arquivo_valido(nome) && !tamanho_nome_cifra_valido(nome, decifrar))
        return erro("Erro: nome de arquivo longo demais.");

    if (!nome_saida_cifra(nome, decifrar, nome_saida, sizeof(nome_saida)))
        return erro("Erro: nome de arquivo invalido (ate 81 caracteres para cifrar e 89 para decifrar).");

    FILE *entrada = fopen(nome, "rb");

    if (!entrada)
        return erro(errno == ENOENT ? "Erro: arquivo nao encontrado." :
                    "Erro: nao foi possivel abrir o arquivo de entrada.");

    FILE *saida = abrir_arquivo_exclusivo(nome_saida, 1);

    if (!saida) {
        fclose(entrada);
        return erro("Erro: nao foi possivel criar a saida (verifique se ja existe).");
    }

    u8 bloco[CIFRA_TAM_BLOCO], resultado[CIFRA_TAM_BLOCO];
    u32 contador = 1;
    size_t lidos, total = 0;
    int falha = 0;

    while ((lidos = fread(bloco, 1, sizeof(bloco), entrada)) > 0) {
        total += lidos;

        if (total > CIFRA_LIMITE_ARQUIVO) {
            puts("Erro: arquivo maior que 10 MiB.");
            falha = 1;
            break;
        }

        if (chacha20(chave, contador, nonce, bloco, resultado, lidos) ||
            fwrite(resultado, 1, lidos, saida) != lidos) {
            falha = 1;
            break;
        }

        contador += (u32)((lidos + 63) / 64);
    }

    limpar(bloco, sizeof(bloco));
    limpar(resultado, sizeof(resultado));

    if (ferror(entrada))
        falha = 1;
    if (fclose(entrada) != 0)
        falha = 1;
    if (fclose(saida) != 0)
        falha = 1;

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

int comando_chacha20(const char *args)
{
    char chave_hex[65], nonce_hex[25], nome[CIFRA_TAM_NOME_SAIDA];
    u8 chave[32], nonce[12];
    const char *cursor = args;
    int decifrar, arquivo, resultado;

    if (!args || !ler_acao_modo(&cursor, &decifrar, &arquivo))
        return erro("Erro: use chacha20 cifrar|decifrar -t|-f <chave_hex> <nonce_hex> <dados>");

    if (!ler_palavra(&cursor, chave_hex, sizeof(chave_hex)) ||
        hex_para_bytes(chave_hex, chave, sizeof(chave))) {
        limpar(chave_hex, sizeof(chave_hex));
        limpar(chave, sizeof(chave));
        return erro("Erro: a chave deve conter exatamente 64 caracteres hexadecimais.");
    }

    limpar(chave_hex, sizeof(chave_hex));

    if (!ler_palavra(&cursor, nonce_hex, sizeof(nonce_hex)) ||
        hex_para_bytes(nonce_hex, nonce, sizeof(nonce))) {
        limpar(chave, sizeof(chave));
        return erro("Erro: o nonce deve conter exatamente 24 caracteres hexadecimais.");
    }

    if (!arquivo) {
        resultado = chacha20_texto(cursor, decifrar, chave, nonce);
    } else if (!ler_palavra(&cursor, nome, sizeof(nome)) ||
               cursor[strspn(cursor, " \t")] != '\0') {
        resultado = erro("Erro: informe somente um nome de arquivo.");
    } else {
        resultado = chacha20_arquivo(nome, decifrar, chave, nonce);
    }

    limpar(chave, sizeof(chave));
    return resultado;
}