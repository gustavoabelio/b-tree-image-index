#include <stdio.h>
#include <string.h>
#include "arvore_b.h"

// função auxiliar para processar a inserção de múltiplos limiares
void processar_insercao(char* path) {
    FILE *f = fopen(path, "r");
    if(!f) { 
        printf("[ERRO] Nao foi possivel abrir o arquivo: %s\n", path); 
        return; 
    }

    // tenta ler a imagem
    Imagem img = ler_pgm(f);
    fclose(f);
    
    int n;
    printf(">> Quantos limiares deseja aplicar? ");
    if (scanf("%d", &n) != 1) return; 

    for(int i = 0; i < n; i++) {
        int l;
        printf("   Limiar %d (0-255): ", i+1);
        scanf("%d", &l);
        inserir_imagem_banco(path, l, &img);
    }

    liberar_imagem(&img);
    printf("[SUCESSO] Insercoes concluidas para '%s'.\n", path);
}

void exibir_menu() {
    printf(" 1. Inserir Imagem\n");
    printf(" 2. Remover Imagem\n");
    printf(" 3. Listar Imagens\n");
    printf(" 4. Compactar Dados\n");
    printf(" 5. Debug (Ver Paginas e Offsets)\n");
    printf(" 0. Sair\n");
    printf("Escolha uma opcao: ");
}

int main() {
    // inicializa o sistema (carrega ou cria btree.idx)
    inicializar_sistema(NULL, NULL); 

    int opcao;
    char arquivo[256];
    int limiar;

    do {
        exibir_menu();
        
        if (scanf("%d", &opcao) != 1) {
            while (getchar() != '\n'); 
            opcao = -1; 
        }

        switch(opcao) {
            case 1: // inserir
                printf("\nInserir Nova Imagem\n");
                printf("Nome do arquivo PGM: ");
                scanf("%255s", arquivo);
                processar_insercao(arquivo);
                break;

            case 2: // remover
                printf("\nRemover Imagem\n");
                printf("Nome do arquivo: ");
                scanf("%255s", arquivo);
                printf("Limiar da imagem a remover: ");
                scanf("%d", &limiar);
                remover_imagem_banco(arquivo, limiar);
                break;

            case 3: // print
                printf("\nListagem de Chaves\n");
                imprimir_chaves();
                break;

            case 4: // compactar
                printf("\nCompactacao\n");
                printf("Isso pode levar alguns instantes...\n");
                compactar_dados();
                break;

            case 5: // debug
                printf("\nDebug Estrutural\n");
                debug_imprimir_paginas();
                break;

            case 0: // sair
                printf("\nEncerrando sistema...\n");
                break;

            default:
                printf("\n[!] Opcao invalida. Tente novamente.\n");
        }

    } while(opcao != 0);

    finalizar_sistema(); // libera memória da raiz virtual
    return 0;
}