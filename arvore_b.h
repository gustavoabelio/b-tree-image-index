#ifndef ARVORE_B_H
#define ARVORE_B_H

#include "imagem.h"

#define ORDEM 3
#define MAX_CHAVES (ORDEM - 1) 
#define MAX_FILHOS ORDEM       
#define MAX_NOME 256
#define NULO -1L
#define ARQ_INDICE "btree.idx"
#define ARQ_DADOS  "dados.dat"

// cabeçalho para rastrear a raiz no arquivo
typedef struct {
    long offset_raiz;
} Cabecalho;

// chave da árvore
typedef struct {
    char nome_arquivo[MAX_NOME];
    int limiar;
    long offset_dados;  // ponteiro para blob da imagem 
    int removido;       // 0 = ativo, 1 = removido 
} Chave;

// página da árvore-B
typedef struct {
    int num_chaves;
    Chave chaves[MAX_CHAVES];
    long filhos[MAX_FILHOS];
    int folha;
    long meu_offset;    // offset no arquivo
} Pagina;

// debug solicitado 
void debug_imprimir_paginas();

// sistema
void inicializar_sistema(const char* idx, const char* dat);
void finalizar_sistema();

// operações principais
void inserir_imagem_banco(char* nome_arq, int limiar, Imagem* img);
void remover_imagem_banco(char* nome_arq, int limiar);

void imprimir_chaves();
void compactar_dados();   // reconstrução completa 

#endif
