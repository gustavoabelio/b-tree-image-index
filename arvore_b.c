#include "arvore_b.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char ARQ_ARVORE[256] = ARQ_INDICE;
char ARQ_BLOBS[256] = ARQ_DADOS;
Pagina *raiz_virtual = NULL;

// debug para imprimir todas as páginas 
void debug_imprimir_paginas() {
    FILE *f = fopen(ARQ_ARVORE, "rb");
    if (!f) {
        printf("Arquivo de índice inexistente: %s\n", ARQ_ARVORE);
        return;
    }

    Cabecalho cab;
    if (fread(&cab, sizeof(Cabecalho), 1, f) != 1) {
        printf("Erro ao ler cabeçalho.\n");
        fclose(f);
        return;
    }

    printf("=== DEBUG: PÁGINAS DA ÁRVORE-B (%s) ===\n", ARQ_ARVORE);
    printf("Raiz atual no offset: %ld\n\n", cab.offset_raiz);

    long offset = ftell(f); // posição logo após o cabeçalho
    int pagina_num = 0;
    Pagina p;

    while (fread(&p, sizeof(Pagina), 1, f) == 1) {
        printf("------ Página %d (offset %ld) ------\n", pagina_num, offset);
        printf("folha = %d\n", p.folha);
        printf("num_chaves = %d\n", p.num_chaves);

        for (int i = 0; i < p.num_chaves; i++) {
            printf("   [%d] nome=\"%s\", limiar=%d, removido=%d, offset_blob=%ld\n",
                   i,
                   p.chaves[i].nome_arquivo,
                   p.chaves[i].limiar,
                   p.chaves[i].removido,
                   p.chaves[i].offset_dados);
        }
        printf("Filhos:\n");
        for (int i = 0; i < MAX_FILHOS; i++) {
            printf("   filho[%d] = %ld\n", i, p.filhos[i]);
        }
        printf("\n");

        offset += sizeof(Pagina);
        pagina_num++;
    }

    fclose(f);
}

// nome dos arquivos
void set_filenames(const char* idx, const char* dat) {
    if(idx) strncpy(ARQ_ARVORE, idx, sizeof(ARQ_ARVORE)-1);
    if(dat) strncpy(ARQ_BLOBS, dat, sizeof(ARQ_BLOBS)-1);
}

// cabeçalho e páginas
long ler_cabecalho() {
    FILE *f = fopen(ARQ_ARVORE, "rb");
    if (!f) return NULO;
    Cabecalho cab;
    if (fread(&cab, sizeof(Cabecalho), 1, f) != 1) { fclose(f); return NULO; }
    fclose(f);
    return cab.offset_raiz;
}

void atualizar_cabecalho(long off_raiz) {
    FILE *f = fopen(ARQ_ARVORE, "rb+");
    if (!f) f = fopen(ARQ_ARVORE, "wb+");
    Cabecalho cab = { off_raiz };
    fseek(f, 0, SEEK_SET);
    fwrite(&cab, sizeof(Cabecalho), 1, f);
    fflush(f);
    fclose(f);
}

void ler_pagina(long offset, Pagina *p) {
    if (offset == NULO) return;
    FILE *f = fopen(ARQ_ARVORE, "rb");
    if(!f) return;
    fseek(f, offset, SEEK_SET);
    if (fread(p, sizeof(Pagina), 1, f) != 1) {
        // página inválida: inicializa para evitar lixo
        memset(p, 0, sizeof(Pagina));
        for (int i = 0; i < MAX_FILHOS; i++) p->filhos[i] = NULO;
    }
    p->meu_offset = offset;
    fclose(f);
}

void escrever_pagina(Pagina *p) {
    FILE *f = fopen(ARQ_ARVORE, "rb+");
    if (!f) f = fopen(ARQ_ARVORE, "wb+");
    fseek(f, p->meu_offset, SEEK_SET);
    fwrite(p, sizeof(Pagina), 1, f);
    fflush(f);
    fclose(f);
}

long alocar_pagina() {
    FILE *f = fopen(ARQ_ARVORE, "rb+");
    if (!f) f = fopen(ARQ_ARVORE, "wb+");
    fseek(f, 0, SEEK_END);
    long off = ftell(f);
    Pagina vazia;
    memset(&vazia, 0, sizeof(Pagina));
    for (int i = 0; i < MAX_FILHOS; i++) vazia.filhos[i] = NULO;
    // garante cabeçalho reservado
    if (off < (long)sizeof(Cabecalho)) {
        Cabecalho cab = {NULO};
        fseek(f, 0, SEEK_SET);
        fwrite(&cab, sizeof(Cabecalho), 1, f);
        off = ftell(f);
    }
    fwrite(&vazia, sizeof(Pagina), 1, f);
    fflush(f);
    fclose(f);
    return off;
}

// comparação entre duas chaves
int comparar(Chave c1, Chave c2) {
    int r = strcmp(c1.nome_arquivo, c2.nome_arquivo);
    if (r != 0) return r;
    return c1.limiar - c2.limiar;
}
// compara nome+limiar com uma chave existente 
int comparar_nome_limiar(const char *nome, int limiar, const Chave *c) {
    int r = strcmp(nome, c->nome_arquivo);
    if (r != 0) return r;
    return limiar - c->limiar;
}

// blobs
long salvar_blob(Imagem *img, int limiar) {
    Imagem temp;
    temp.largura = img->largura;
    temp.altura = img->altura;
    temp.max_cinza = img->max_cinza;
    temp.pixels = (short int*) malloc(temp.largura * temp.altura * sizeof(short int));
    memcpy(temp.pixels, img->pixels, temp.largura * temp.altura * sizeof(short int));

    binarizar_imagem(&temp, limiar);

    short int primeiro_pixel;
    long num_counts;
    unsigned short* rle_data = codificar_rle(&temp, &primeiro_pixel, &num_counts);

    FILE *fp = fopen(ARQ_BLOBS, "ab");
    if (!fp) fp = fopen(ARQ_BLOBS, "wb");
    fseek(fp, 0, SEEK_END);
    long offset = ftell(fp);

    fwrite(&temp.largura, sizeof(int), 1, fp);
    fwrite(&temp.altura, sizeof(int), 1, fp);
    fwrite(&limiar, sizeof(int), 1, fp);
    fwrite(&primeiro_pixel, sizeof(short int), 1, fp);
    fwrite(&num_counts, sizeof(long), 1, fp);
    if (num_counts > 0 && rle_data) fwrite(rle_data, sizeof(unsigned short), num_counts, fp);

    fflush(fp);
    fclose(fp);
    free(rle_data);
    free(temp.pixels);
    return offset;
}

// inserção
typedef struct {
    Chave k;
    long filho_dir;
    int promo;
} RetornoInsert;

// função recursiva de inserção que retorna promoção se houver 
RetornoInsert insere_rec(long offset, Chave k) {
    if (offset == NULO) return (RetornoInsert){ .filho_dir = NULO, .promo = 0 };

    Pagina p;
    ler_pagina(offset, &p);

    int i = 0;
    while (i < p.num_chaves && comparar(k, p.chaves[i]) > 0) i++;

    if (i < p.num_chaves && comparar(k, p.chaves[i]) == 0) {
        if (p.chaves[i].removido) {
            p.chaves[i] = k;
            p.chaves[i].removido = 0;
            escrever_pagina(&p);
            printf("Chave [removida] reativada.\n");
        } else {
            printf("Erro: Chave ja existe.\n");
        }
        return (RetornoInsert){ .filho_dir = NULO, .promo = 0 };
    }

    RetornoInsert ret = { .filho_dir = NULO, .promo = 0 };

    if (!p.folha) {
        ret = insere_rec(p.filhos[i], k);
        if (!ret.promo) return ret;
        k = ret.k;
    }

    if (p.num_chaves < MAX_CHAVES) {
        for (int j = p.num_chaves; j > i; j--) {
            p.chaves[j] = p.chaves[j-1];
            p.filhos[j+1] = p.filhos[j];
        }
        p.chaves[i] = k;
        p.filhos[i+1] = ret.filho_dir;
        p.num_chaves++;
        escrever_pagina(&p);
        return (RetornoInsert){ .filho_dir = NULO, .promo = 0 };
    } else {
        Chave temp_k[MAX_CHAVES + 1];
        long temp_f[MAX_FILHOS + 1];

        // copiar chaves e filhos para arrays temporários inserindo k e ret.filho_dir
        int ki = 0;
        for (int j = 0; j < p.num_chaves; j++) temp_k[ki++] = p.chaves[j];

        // inserir k na posição ordenada em temp_k 
        // ache posição pos_k em 0..3 onde k deve ficar
        int pos_k = 0;
        while (pos_k < MAX_CHAVES && comparar(temp_k[pos_k], k) < 0) pos_k++;
        for (int j = MAX_CHAVES; j > pos_k; j--) temp_k[j] = temp_k[j-1];
        temp_k[pos_k] = k;

        // montar temp_f a partir de p.filhos, inserindo ret.filho_dir em pos_k+1
        // filhos originais contêm p.num_chaves + 1 = MAX_FILHOS
        for (int j = 0; j <= p.num_chaves; j++) temp_f[j] = p.filhos[j];
        // shift filhos à direita a partir de pos_k+1
        for (int j = p.num_chaves + 1; j > pos_k + 1; j--) temp_f[j] = temp_f[j-1];
        temp_f[pos_k + 1] = ret.filho_dir;

        // mediana é índice 1 (0..2)
        Chave sobe = temp_k[1];

        // construir esquerda (p) com temp_k[0] e filhos temp_f[0..1]
        p.num_chaves = 1;
        p.chaves[0] = temp_k[0];
        p.filhos[0] = temp_f[0];
        p.filhos[1] = temp_f[1];
        for (int z = 2; z < MAX_FILHOS; z++) p.filhos[z] = NULO;

        // nova página direita
        Pagina nova;
        memset(&nova, 0, sizeof(Pagina));
        nova.meu_offset = alocar_pagina();
        nova.folha = p.folha;
        nova.num_chaves = 1;
        nova.chaves[0] = temp_k[2];
        nova.filhos[0] = temp_f[2];
        nova.filhos[1] = temp_f[3];
        for (int z = 2; z < MAX_FILHOS; z++) nova.filhos[z] = NULO;

        escrever_pagina(&p);
        escrever_pagina(&nova);

        return (RetornoInsert){sobe, nova.meu_offset, 1};
    }
}

// inserção que salva blob e usa insere_rec 
void inserir_imagem_banco(char* nome_arq, int limiar, Imagem* img) {
    if (!raiz_virtual) inicializar_sistema(NULL, NULL);

    long blob_offset = salvar_blob(img, limiar);

    Chave k;
    strncpy(k.nome_arquivo, nome_arq, MAX_NOME-1);
    k.nome_arquivo[MAX_NOME-1] = '\0';
    k.limiar = limiar;
    k.offset_dados = blob_offset;
    k.removido = 0;

    if (raiz_virtual->meu_offset == NULO) {
        raiz_virtual->meu_offset = alocar_pagina();
        raiz_virtual->folha = 1;
        raiz_virtual->num_chaves = 1;
        raiz_virtual->chaves[0] = k;
        for (int i = 0; i < MAX_FILHOS; i++) raiz_virtual->filhos[i] = NULO;
        escrever_pagina(raiz_virtual);
        atualizar_cabecalho(raiz_virtual->meu_offset);
        return;
    }

    RetornoInsert res = insere_rec(raiz_virtual->meu_offset, k);

    if (res.promo) {
        Pagina nova_raiz;
        memset(&nova_raiz, 0, sizeof(Pagina));
        nova_raiz.meu_offset = alocar_pagina();
        nova_raiz.folha = 0;
        nova_raiz.num_chaves = 1;
        nova_raiz.chaves[0] = res.k;
        nova_raiz.filhos[0] = raiz_virtual->meu_offset;
        nova_raiz.filhos[1] = res.filho_dir;
        for (int i = 2; i < MAX_FILHOS; i++) nova_raiz.filhos[i] = NULO;

        escrever_pagina(&nova_raiz);
        atualizar_cabecalho(nova_raiz.meu_offset);
        *raiz_virtual = nova_raiz;
    } else {
        ler_pagina(raiz_virtual->meu_offset, raiz_virtual);
    }
}

// remoção
int remover_rec(long offset, char *nome, int limiar) {
    if (offset == NULO) return 0;
    Pagina p;
    ler_pagina(offset, &p);

    int i = 0;
    while (i < p.num_chaves && comparar_nome_limiar(nome, limiar, &p.chaves[i]) > 0) i++;

    if (i < p.num_chaves && strcmp(nome, p.chaves[i].nome_arquivo) == 0 && limiar == p.chaves[i].limiar) {
        if (p.chaves[i].removido) return 0;
        p.chaves[i].removido = 1;
        escrever_pagina(&p);
        return 1;
    }

    if (p.folha) return 0;
    return remover_rec(p.filhos[i], nome, limiar);
}

void remover_imagem_banco(char* nome_arq, int limiar) {
    if (!raiz_virtual) return;
    if (remover_rec(raiz_virtual->meu_offset, nome_arq, limiar)) {
        printf("Imagem removida com sucesso (logicamente).\n");
    } else {
        printf("Chave nao encontrada ou ja removida.\n");
    }
}

// impressão ordenada
void imprimir_rec(long offset) {
    if (offset == NULO) return;
    Pagina p;
    ler_pagina(offset, &p);

    for (int i = 0; i < p.num_chaves; i++) {
        if (!p.folha) imprimir_rec(p.filhos[i]);

        char status[10] = "";
        if (p.chaves[i].removido) strcpy(status, "[REM]");

        printf("Img: %-15s | L: %3d | Offset: %ld %s\n",
               p.chaves[i].nome_arquivo, p.chaves[i].limiar,
               p.chaves[i].offset_dados, status);
    }
    if (!p.folha) imprimir_rec(p.filhos[p.num_chaves]);
}

void imprimir_chaves() {
    if (!raiz_virtual || raiz_virtual->meu_offset == NULO) {
        printf("Arvore vazia.\n");
        return;
    }
    imprimir_rec(raiz_virtual->meu_offset);
}

// insere uma chave já construída sem salvar blob de novo 
void inserir_chave_direta(Chave k) {
    if (!raiz_virtual) inicializar_sistema(NULL, NULL);

    if (raiz_virtual->meu_offset == NULO) {
        raiz_virtual->meu_offset = alocar_pagina();
        raiz_virtual->folha = 1;
        raiz_virtual->num_chaves = 1;
        raiz_virtual->chaves[0] = k;
        for (int i = 0; i < MAX_FILHOS; i++) raiz_virtual->filhos[i] = NULO;
        escrever_pagina(raiz_virtual);
        atualizar_cabecalho(raiz_virtual->meu_offset);
        return;
    }

    RetornoInsert res = insere_rec(raiz_virtual->meu_offset, k);
    if (res.promo) {
        Pagina nova_raiz;
        memset(&nova_raiz, 0, sizeof(Pagina));
        nova_raiz.meu_offset = alocar_pagina();
        nova_raiz.folha = 0;
        nova_raiz.num_chaves = 1;
        nova_raiz.chaves[0] = res.k;
        nova_raiz.filhos[0] = raiz_virtual->meu_offset;
        nova_raiz.filhos[1] = res.filho_dir;
        for (int i = 2; i < MAX_FILHOS; i++) nova_raiz.filhos[i] = NULO;
        escrever_pagina(&nova_raiz);
        atualizar_cabecalho(nova_raiz.meu_offset);
        *raiz_virtual = nova_raiz;
    } else {
        ler_pagina(raiz_virtual->meu_offset, raiz_virtual);
    }
}

// copia árvore do arquivo antigo para a nova sem decodificar imagens e copia bytes dos blobs e regrava em novo arquivo de blobs 
void copiar_arvore_rec(long offset_old, FILE *fp_old_idx, FILE *fp_old_dat, FILE *fp_new_dat) {
    if (offset_old == NULO) return;

    Pagina p;
    fseek(fp_old_idx, offset_old, SEEK_SET);
    if (fread(&p, sizeof(Pagina), 1, fp_old_idx) != 1) return;

    for (int i = 0; i < p.num_chaves; i++) {
        if (!p.folha) copiar_arvore_rec(p.filhos[i], fp_old_idx, fp_old_dat, fp_new_dat);

        if (!p.chaves[i].removido) {
            // lê cabeçalho do blob antigo
            long old_pos = p.chaves[i].offset_dados;
            fseek(fp_old_dat, old_pos, SEEK_SET);
            int w, h, limiar;
            short pri;
            long nc;
            if (fread(&w, sizeof(int), 1, fp_old_dat) != 1) continue;
            fread(&h, sizeof(int), 1, fp_old_dat);
            fread(&limiar, sizeof(int), 1, fp_old_dat);
            fread(&pri, sizeof(short), 1, fp_old_dat);
            fread(&nc, sizeof(long), 1, fp_old_dat);

            unsigned short *buf = NULL;
            if (nc > 0) {
                buf = (unsigned short*) malloc(nc * sizeof(unsigned short));
                if (fread(buf, sizeof(unsigned short), nc, fp_old_dat) != (size_t)nc) {
                    free(buf); buf = NULL;
                }
            }

            // escreve no novo arquivo de blobs 
            fseek(fp_new_dat, 0, SEEK_END);
            long novo_pos = ftell(fp_new_dat);
            fwrite(&w, sizeof(int), 1, fp_new_dat);
            fwrite(&h, sizeof(int), 1, fp_new_dat);
            fwrite(&limiar, sizeof(int), 1, fp_new_dat);
            fwrite(&pri, sizeof(short), 1, fp_new_dat);
            fwrite(&nc, sizeof(long), 1, fp_new_dat);
            if (nc > 0 && buf) fwrite(buf, sizeof(unsigned short), nc, fp_new_dat);
            fflush(fp_new_dat);

            // cria chave nova com offset atualizado e insere direto na nova árvore
            Chave k = p.chaves[i];
            k.offset_dados = novo_pos;
            k.removido = 0;
            inserir_chave_direta(k);

            if (buf) free(buf);
        }
    }

    if (!p.folha) copiar_arvore_rec(p.filhos[p.num_chaves], fp_old_idx, fp_old_dat, fp_new_dat);
}

void compactar_dados() {
    printf("Iniciando compactacao...\n");
    finalizar_sistema();

    char idx_old[300], dat_old[300];
    snprintf(idx_old, sizeof(idx_old), "%s.old", ARQ_ARVORE);
    snprintf(dat_old, sizeof(dat_old), "%s.old", ARQ_BLOBS);

    remove(idx_old); remove(dat_old);
    if (rename(ARQ_ARVORE, idx_old) != 0) {
        printf("Erro ao renomear arquivo de indice.\n");
        // tenta reabrir sistema mesmo em erro
        inicializar_sistema(NULL, NULL);
        return;
    }
    if (rename(ARQ_BLOBS, dat_old) != 0) {
        printf("Erro ao renomear arquivo de blobs.\n");
        rename(idx_old, ARQ_ARVORE); 
        inicializar_sistema(NULL, NULL);
        return;
    }

    FILE *fp_old_idx = fopen(idx_old, "rb");
    FILE *fp_old_dat = fopen(dat_old, "rb");
    FILE *fp_new_dat = fopen(ARQ_BLOBS, "wb+"); // novo arquivo de blobs

    if (!fp_old_idx || !fp_old_dat || !fp_new_dat) {
        printf("Erro ao abrir arquivos para compactacao.\n");
        if (fp_old_idx) fclose(fp_old_idx);
        if (fp_old_dat) fclose(fp_old_dat);
        if (fp_new_dat) fclose(fp_new_dat);
        // tenta restaurar
        rename(idx_old, ARQ_ARVORE);
        rename(dat_old, ARQ_BLOBS);
        inicializar_sistema(NULL, NULL);
        return;
    }

    // inicializa nova árvore vazia
    inicializar_sistema(NULL, NULL);

    // lê cabeçalho antigo e copia recursivamente
    Cabecalho cab;
    fseek(fp_old_idx, 0, SEEK_SET);
    if (fread(&cab, sizeof(Cabecalho), 1, fp_old_idx) == 1) {
        copiar_arvore_rec(cab.offset_raiz, fp_old_idx, fp_old_dat, fp_new_dat);
    }

    fclose(fp_old_idx);
    fclose(fp_old_dat);
    fclose(fp_new_dat);

    printf("Compactacao concluida.\n");
}

void inicializar_sistema(const char* idx, const char* dat) {
    if (idx && dat) set_filenames(idx, dat);

    raiz_virtual = malloc(sizeof(Pagina));
    long off = ler_cabecalho();

    if (off == NULO) {
        raiz_virtual->meu_offset = NULO;
        raiz_virtual->num_chaves = 0;
        raiz_virtual->folha = 1;
        atualizar_cabecalho(NULO);
    } else {
        ler_pagina(off, raiz_virtual);
    }
}

void finalizar_sistema() {
    if (raiz_virtual) {
        free(raiz_virtual);
        raiz_virtual = NULL;
    }
}
