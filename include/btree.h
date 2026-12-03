#ifndef BTREE_H
#define BTREE_H
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#define ORDEM 2     //PARÂMETRO DA ÁRVORE, M = 2
#define MAX_CHAVES (2 * ORDEM)      //MÁXIMO DE CHAVES POR PAGINA, 2 * 2 = 4
#define MAX_FILHOS (MAX_CHAVES + 1)     //MÁXIMO DE FILHOS DE UMA PAG
#define PAGINA_NULA (-1)    //NÃO EXITE PAG, COMO SE FOSSE UM NULL

//INFORMAÇÕES DE PÁGINAS
typedef struct
{
    int quantidade;     //QUANTAS CHAVES ESTÃO EM USO (DE 0 A MAX_CHAVES)
    int chaves[MAX_CHAVES];     //AS CHAVES, OU SEJA OS IDs DOS LIVROS
    int64_t offsets_dados[MAX_CHAVES];      //A POSIÇÃO DA CHAVE NO ARQUIVO
    int filhos[MAX_FILHOS]; /* números de páginas em indice.dat */     
    bool folha;     //SE FOR TRUE A PAG É UMA FOLHA, SE FOR FALSE NÃO E FOLHA
} PaginaB;

typedef struct
{
    int raiz;       //NÚMERO DA PAG QUE E A RAIZ
    int proxima_pagina;     //NUM DA PROX PAG LIVRE, PARA SABER ONDE CRIAR PAG NOVA
} CabecalhoIndice;

//PARA QUANDO UMA PAG "ENCHER", DIVIDE, E CHAVE "SOBRE" PAEA O PAI, DADOS DESSA SUBIDA
typedef struct
{
    bool promoveu;      //HOUVE DIVISÃO?
    int chave;      //A CHAVE QUE SOBE
    int64_t offset_dados;       //O OFFSET DA CHAVE Q SOBE
    int nova_pagina_direita;    //NUM DA PAG NOVA CRIADA NA DIVISÃO
} Promocao;

typedef struct
{
    FILE *arquivo;      //ARQUIVO
    CabecalhoIndice cabecalho;      //COPIA DO CABEÇALHO NA MEMORIA
} ArvoreB;

bool btree_criar(const char *, ArvoreB *);
bool btree_abrir(const char *, ArvoreB *);
void btree_fechar(ArvoreB *);
bool btree_ler_pagina(ArvoreB *, int, PaginaB *);
bool btree_escrever_pagina(ArvoreB *, int, const PaginaB *);
int btree_alocar_pagina(ArvoreB *, const PaginaB *);
bool btree_buscar(ArvoreB *, int, int64_t *);
bool btree_inserir(ArvoreB *, int, int64_t);
bool btree_remover(ArvoreB *, int);
void btree_imprimir(ArvoreB *); 
#endif