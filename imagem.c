#include "imagem.h"

// pula comentários iniciados por '#' 
void pular_comentarios(FILE *fp) {
    int ch;
    while ((ch = fgetc(fp)) != EOF && isspace(ch));
    if (ch == '#') {
        while ((ch = fgetc(fp)) != EOF && ch != '\n');
        pular_comentarios(fp);
    } else {
        ungetc(ch, fp);
    }
}

Imagem ler_pgm(FILE* arq_img) {
    Imagem img;
    char tipo[3]; 
    
    if (!fscanf(arq_img, "%2s", tipo)) {
        fprintf(stderr, "Erro fatal: Arquivo vazio ou ilegível.\n");
        exit(EXIT_FAILURE);
    }
    
    pular_comentarios(arq_img);
    if (fscanf(arq_img, "%d %d", &img.largura, &img.altura) != 2) {
        fprintf(stderr, "Erro ao ler dimensões.\n"); exit(EXIT_FAILURE);
    }
    
    pular_comentarios(arq_img);
    if (fscanf(arq_img, "%d", &img.max_cinza) != 1) {
        fprintf(stderr, "Erro ao ler max_cinza.\n"); exit(EXIT_FAILURE);
    }
    
    img.pixels = (short int*) calloc(img.largura * img.altura, sizeof(short int));
    if (!img.pixels) exit(EXIT_FAILURE);

    if (strcmp(tipo, "P2") == 0) {
        for (int i = 0; i < img.largura * img.altura; i++) {
            if (fscanf(arq_img, "%hd", &img.pixels[i]) != 1) break;
        }
    } else if (strcmp(tipo, "P5") == 0) {
        fgetc(arq_img);
        unsigned char *buffer = (unsigned char*) malloc(img.largura * img.altura);
        if (!buffer) exit(EXIT_FAILURE);
        size_t lidos = fread(buffer, sizeof(unsigned char), img.largura * img.altura, arq_img);
        if (lidos < (size_t)(img.largura * img.altura)) fprintf(stderr, "Aviso: PGM P5 incompleto.\n");
        for (int i = 0; i < img.largura * img.altura; i++) img.pixels[i] = (short int) buffer[i];
        free(buffer);
    } else {
        fprintf(stderr, "Formato desconhecido: %s\n", tipo);
        free(img.pixels);
        exit(EXIT_FAILURE);
    }
    return img;
}

// escreve imagem em formato PGM P2
void escrever_pgm(const char *nome_arquivo, const Imagem *img) {
    FILE *fp = fopen(nome_arquivo, "w");
    if (!fp) return;
    fprintf(fp, "P2\n# Criado por B-Tree RLE\n%d %d\n%d\n", img->largura, img->altura, img->max_cinza);
    for (int i = 0; i < img->largura * img->altura; i++) {
        fprintf(fp, "%d ", img->pixels[i]);
        if ((i + 1) % 17 == 0) fprintf(fp, "\n");
    }
    fclose(fp);
}

void liberar_imagem(Imagem *img) {
    if (img && img->pixels) {
        free(img->pixels);
        img->pixels = NULL;
    }
}

// converte imagem para binária baseada no limiar 
void binarizar_imagem(Imagem *img, int limiar) {
    int total = img->largura * img->altura;
    for (int i = 0; i < total; i++) {
        img->pixels[i] = (img->pixels[i] < limiar) ? 0 : img->max_cinza;
    }
}

// aplica RLE na imagem binarizada 
unsigned short* codificar_rle(const Imagem* img, short int* valor_primeiro_pixel, long* num_contagens) {
    long total = img->largura * img->altura;
    if (total == 0) { *num_contagens = 0; return NULL; }

    unsigned short *contagens = (unsigned short*) malloc(total * sizeof(unsigned short));
    *valor_primeiro_pixel = img->pixels[0];
    int atual = img->pixels[0];
    int count = 0;
    long idx = 0;

    for (long i = 0; i < total; i++) {
        if (img->pixels[i] == atual) {
            count++;
            if (count == 65535) {
                contagens[idx++] = 65535;
                contagens[idx++] = 0; 
                count = 0;
            }
        } else {
            contagens[idx++] = (unsigned short) count;
            atual = img->pixels[i];
            count = 1;
        }
    }
    contagens[idx++] = (unsigned short) count; 
    *num_contagens = idx;
    return (unsigned short*) realloc(contagens, idx * sizeof(unsigned short));
}

// reconstrói imagem a partir de dados RLE 
Imagem decodificar_rle(int w, int h, int max, short int pri, const unsigned short* counts, long n_counts) {
    Imagem img;
    img.largura = w; img.altura = h; img.max_cinza = max;
    img.pixels = (short int*) malloc(w * h * sizeof(short int));
    long k = 0;
    int val = pri;
    for (long i = 0; i < n_counts; i++) {
        for (int j = 0; j < counts[i]; j++) if (k < w * h) img.pixels[k++] = val;
        val = (val == 0) ? max : 0;
    }
    return img;
}