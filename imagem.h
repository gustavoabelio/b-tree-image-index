#ifndef IMAGEM_H
#define IMAGEM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef struct {
    int largura;
    int altura;
    int max_cinza;
    short int *pixels; 
} Imagem;

Imagem ler_pgm(FILE* arq_img);
void escrever_pgm(const char *nome_arquivo, const Imagem *img);
void liberar_imagem(Imagem *img);

// processamento 
void binarizar_imagem(Imagem *img, int limiar);

// RLE 
unsigned short* codificar_rle(const Imagem* img, short int* valor_primeiro_pixel, long* num_contagens);
Imagem decodificar_rle(int largura, int altura, int max_cinza, short int valor_primeiro_pixel, const unsigned short* contagens, long num_contagens);

#endif