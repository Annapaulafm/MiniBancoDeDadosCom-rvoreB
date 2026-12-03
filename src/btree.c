#include "../include/btree.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

/* ============================================================
 * FUNÇÕES DE APOIO À PERSISTÊNCIA
 * ============================================================ */

static long offset_pagina(int numero)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * OFFSET_PAGINA(numero)
     *
     *     offset ← tamanho_do_cabecalho
     *               + numero * tamanho_de_uma_pagina
     *
     *     retornar offset
     *
     * Objetivo:
     * converter o número lógico de uma página em uma posição
     * física dentro de indice.dat.
     */

    long offset = sizeof(CabecalhoIndice) + numero * sizeof(PaginaB);

    return offset;
}

static void pagina_inicializar(PaginaB *pagina, bool folha)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * PAGINA_INICIALIZAR(pagina, folha)
     *
     *     pagina.quantidade ← 0
     *     pagina.folha ← folha
     *
     *     para cada posição de chave
     *         chave ← valor padrão
     *         offset_dados ← inválido(-1)
     *
     *     para cada posição de filho
     *         filho ← PAGINA_NULA
     */

    pagina->quantidade = 0;
    pagina->folha = folha;
    for(int i = 0; i < MAX_CHAVES; i++){
        pagina->chaves[i] = 0;
        pagina->offsets_dados[i] = -1;
    }

    for(int i = 0; i < MAX_FILHOS; i++){
        pagina->filhos[i] = PAGINA_NULA;
    }
}

static bool salvar_cabecalho(ArvoreB *arvore)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * SALVAR_CABECALHO(arvore)
     *
     *     posicionar arquivo no início
     *     escrever cabecalho
     *
     *     se escrita falhou
     *         retornar falso
     *
     *     forçar gravação
     *     retornar verdadeiro
     */

    if (fseek(arvore->arquivo, 0, SEEK_SET) != 0) {
        return false;
    }

    if (fwrite(
        &arvore->cabecalho,
        sizeof(CabecalhoIndice),
        1,
        arvore->arquivo
    ) != 1) {
        return false;
    }

    fflush(arvore->arquivo);
    return true;
}

/* ============================================================
 * CRIAÇÃO / ABERTURA / FECHAMENTO
 * ============================================================ */

bool btree_criar(const char *nome_arquivo, ArvoreB *arvore)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * CRIAR_ARVORE(nome)
     *
     *     abrir arquivo para leitura/escrita, sobrescrevendo
     *
     *     se falhou
     *         retornar falso
     *
     *     raiz ← PAGINA_NULA
     *     proxima_pagina ← 0
     *
     *     salvar cabeçalho
     *     retornar resultado
     */

    arvore->arquivo = fopen(nome_arquivo, "w+b");

    if (arvore->arquivo == NULL) {
        return false;
    }

    arvore->cabecalho.raiz = PAGINA_NULA;
    arvore->cabecalho.proxima_pagina = 0;

    return salvar_cabecalho(arvore);
}

bool btree_abrir(const char *nome_arquivo, ArvoreB *arvore)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * ABRIR_ARVORE(nome)
     *
     *     tentar abrir arquivo existente
     *
     *     se não existe
     *         criar nova árvore
     *
     *     ler cabeçalho
     *
     *     se leitura falhou
     *         fechar arquivo
     *         retornar falso
     *
     *     retornar verdadeiro
     */

    arvore->arquivo = fopen(nome_arquivo, "r+b");

    if (arvore->arquivo == NULL) {
        return btree_criar(nome_arquivo, arvore);
    }

    rewind(arvore->arquivo);

    if (fread(
        &arvore->cabecalho,
        sizeof(CabecalhoIndice),
        1,
        arvore->arquivo
    ) != 1) {
        fclose(arvore->arquivo);
        arvore->arquivo = NULL;
        return false;
    }

    return true;
}

void btree_fechar(ArvoreB *arvore)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * FECHAR_ARVORE(arvore)
     *
     *     se arquivo está aberto
     *         salvar cabeçalho
     *         fechar arquivo
     *         arquivo ← NULO
     */

    if (arvore != NULL && arvore->arquivo != NULL) {
        salvar_cabecalho(arvore);
        fclose(arvore->arquivo);
        arvore->arquivo = NULL;
    }
}

/* ============================================================
 * LEITURA / ESCRITA DE PÁGINAS
 * ============================================================ */

bool btree_ler_pagina(ArvoreB *arvore, int numero, PaginaB *pagina)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * LER_PAGINA(numero)
     *
     *     validar parâmetros
     *
     *     offset ← OFFSET_PAGINA(numero)
     *     posicionar arquivo em offset
     *     ler uma PaginaB
     *
     *     retornar sucesso/falha
     *
     * IMPORTANTE:
     * "numero" é um número de página, NÃO um ponteiro de memória.
     */

    if (
        arvore == NULL ||
        arvore->arquivo == NULL ||
        pagina == NULL ||
        numero < 0
    ) {
        return false;
    }

    if (fseek(arvore->arquivo, offset_pagina(numero), SEEK_SET) != 0) {
        return false;
    }

    return fread(pagina, sizeof(PaginaB), 1, arvore->arquivo) == 1;
}

bool btree_escrever_pagina(
    ArvoreB *arvore,
    int numero,
    const PaginaB *pagina
)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * ESCREVER_PAGINA(numero, pagina)
     *
     *     validar parâmetros
     *
     *     offset ← OFFSET_PAGINA(numero)
     *     posicionar arquivo em offset
     *     escrever página
     *
     *     se falhou
     *         retornar falso
     *
     *     forçar gravação
     *     retornar verdadeiro
     */

    if (
        arvore == NULL ||
        arvore->arquivo == NULL ||
        pagina == NULL ||
        numero < 0
    ) {
        return false;
    }

    if (fseek(arvore->arquivo, offset_pagina(numero), SEEK_SET) != 0) {
        return false;
    }

    if (fwrite(pagina, sizeof(PaginaB), 1, arvore->arquivo) != 1) {
        return false;
    }

    fflush(arvore->arquivo);
    return true;
}

int btree_alocar_pagina(ArvoreB *arvore, const PaginaB *pagina)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * ALOCAR_PAGINA(pagina)
     *
     *     numero ← cabecalho.proxima_pagina
     *     cabecalho.proxima_pagina ← cabecalho.proxima_pagina + 1
     *
     *     escrever pagina no número obtido
     *
     *     se falhou
     *         retornar PAGINA_NULA
     *
     *     salvar cabeçalho
     *
     *     retornar numero
     */

    if (arvore == NULL || arvore->arquivo == NULL || pagina == NULL) {
        return PAGINA_NULA;
    }

    int numero = arvore->cabecalho.proxima_pagina;
    arvore->cabecalho.proxima_pagina++;

    if (!btree_escrever_pagina(arvore, numero, pagina)) {
        return PAGINA_NULA;
    }

    if (!salvar_cabecalho(arvore)) {
        return PAGINA_NULA;
    }

    return numero;
}

/* ============================================================
 * LOCALIZAÇÃO DA POSIÇÃO
 * ============================================================ */

static int encontrar_posicao(const PaginaB *pagina, int chave)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * ENCONTRAR_POSICAO(pagina, chave)
     *
     *     i ← 0
     *
     *     enquanto i < pagina.quantidade
     *           e chave > pagina.chaves[i]
     *
     *         i ← i + 1
     *
     *     retornar i
     *
     * Exemplos:
     *
     * pagina = [10 | 20 | 40]
     *
     * chave = 5  → posição 0
     * chave = 15 → posição 1
     * chave = 30 → posição 2
     * chave = 50 → posição 3
     *
     * Essa posição serve para:
     * - verificar se a chave já existe;
     * - descobrir onde inserir;
     * - descobrir qual filho seguir.
     */

    int i = 0;
    while(i < pagina->quantidade && chave > pagina->chaves[i]){
        i++;
    }
    return i;
}

/* ============================================================
 * INSERÇÃO EM PÁGINA SEM OVERFLOW
 * ============================================================ */

static bool inserir_na_pagina_sem_overflow(
    PaginaB *pagina,
    int posicao,
    int chave,
    int64_t offset_dados,
    int filho_direito
)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * INSERIR_NA_PAGINA_SEM_OVERFLOW(
     *     pagina,
     *     posicao,
     *     chave,
     *     offset,
     *     filhoDireito
     * )
     *
     * 
     *
     *     se pagina está cheia
     *         retornar falso
     *
     *     ------------------------------------------------
     *     1. ABRIR ESPAÇO NAS CHAVES
     *     ------------------------------------------------
     *
     *     para i de pagina.quantidade - 1 até posicao
     *
     *         pagina.chaves[i + 1]
     *             ← pagina.chaves[i]
     *
     *         pagina.offsets_dados[i + 1]
     *             ← pagina.offsets_dados[i]
     */

    if(pagina->chaves == MAX_CHAVES){
        return false;
    }

    for(int i = pagina->quantidade - 1; i > encontrar_posicao(pagina, chave); i--){
        pagina->chaves[i + 1] = pagina->chaves[i];
        pagina->offsets_dados[i + 1] = pagina->offsets_dados[i];
    }
    
    
    /*     ------------------------------------------------
     *     2. ABRIR ESPAÇO NOS FILHOS
     *     ------------------------------------------------
     *
     *     para i de pagina.quantidade até posicao + 1
     *
     *         pagina.filhos[i + 1]
     *             ← pagina.filhos[i]
     */

    for(int i = pagina->quantidade - 1; i > encontrar_posicao(pagina, chave); i--){
        pagina->filhos[i + 1] = pagina->filhos[i];
    }
    
    /*     ------------------------------------------------
     *     3. INSERIR
     *     ------------------------------------------------
     *
     *     pagina.chaves[posicao] ← chave
     *     pagina.offsets_dados[posicao] ← offset
     *
     *     pagina.filhos[posicao + 1]
     *         ← filhoDireito
     *
     *     pagina.quantidade
     *         ← pagina.quantidade + 1
     *
     *     retornar verdadeiro
     */

    pagina->chaves[posicao] = chave;
    pagina->offsets_dados[posicao] = offset_pagina;

    pagina->filhos[posicao + 1] = filho_direito;
    pagina->quantidade = pagina->quantidade + 1;

    return true;
    
    /* ----------------------------------------------------
     * EXEMPLO:
     *
     * antes:
     *
     * chaves  = [20 | 50]
     * filhos  = [1  | 4  | 7]
     *
     * promoção:
     *
     * chave = 35
     * filhoDireito = 6
     *
     * depois:
     *
     * chaves = [20 | 35 | 50]
     * filhos = [1  | 4  | 6  | 7]
     *
     * O filho à esquerda da chave promovida já existia.
     * O split cria apenas a NOVA página direita.
     */
}

/* ============================================================
 * SPLIT
 * ============================================================ */

static Promocao dividir_e_inserir(
    ArvoreB *arvore,
    int numero_pagina,
    PaginaB *pagina,
    int posicao,
    int chave,
    int64_t offset_dados,
    int filho_direito
)
{
    Promocao resultado = {
        .promoveu = false,
        .chave = 0,
        .offset_dados = -1,
        .nova_pagina_direita = PAGINA_NULA
    };

    /*
     * PSEUDOCÓDIGO:
     *
     * DIVIDIR_E_INSERIR(
     *     numeroPagina,
     *     pagina,
     *     posicao,
     *     chave,
     *     offset,
     *     filhoDireito
     * )
     *
     *     criar:
     *
     *         chavesTemp[2m + 1]
     *         offsetsTemp[2m + 1]
     *         filhosTemp[2m + 2]
     *
     *     copiar conteúdo atual da página para os vetores temporários
     *
     *     inserir nova chave/offset na posição correta
     *     inserir novo filho direito em posicao + 1
     */

    int chavesTemp[2 * ORDEM + 1];
    int64_t offsetTemp[2 * ORDEM + 1];
    int filhosTemp[2 * ORDEM + 2];

    for(int i = 0; i < MAX_CHAVES; i++){
        chavesTemp[i] = pagina->chaves[i];
        offsetTemp[i] = pagina->offsets_dados[i];
    }

    for(int i = 0; i < MAX_FILHOS; i++){
        filhosTemp[i] = pagina->filhos[i];
    }

    for(int i = MAX_CHAVES - 1; i >= posicao; i--){
        chavesTemp[i + 1] = chavesTemp[i];
        offsetTemp[i + 1] = offsetTemp[i];
    }

    chavesTemp[posicao] = chave;
    offsetTemp[posicao] = offset_dados;

    for(int i = MAX_FILHOS - 1; i >= posicao + 1; i--){
        filhosTemp[i + 1] = filhosTemp[i];
    }

    filhosTemp[posicao + 1] = filho_direito;
    
    /*     ------------------------------------------------
     *     PARA m = 2:
     *     ------------------------------------------------
     *
     *       [k0 | k1 | k2 | k3 | k4]
     *                   ↑
     *                 meio
     *
     *     chave promovida = k2
     *
     *     página esquerda:
     *
     *       [k0 | k1]
     *
     *     página direita:
     *
     *       [k3 | k4]
     *
     *     ------------------------------------------------
     *     PÁGINA ESQUERDA
     *     ------------------------------------------------
     *
     *     reutilizar a página original:
     *
     *         pagina ← [k0 ... k(m-1)]
     *
     *     se não for folha:
     *         copiar os primeiros m+1 filhos
     *
     *     gravar novamente em numero_pagina
     */

    pagina->quantidade = ORDEM;
    for(int i = 0; i < ORDEM; i++){
        pagina->chaves[i] = chavesTemp[i];
        pagina->offsets_dados[i] = offsetTemp[i];
    }
    
    if(!pagina->folha){
        for(int i = 0; i <= ORDEM; i++){
            pagina->filhos[i] = filhosTemp[i];
        }
    }

    btree_escrever_pagina(arvore, numero_pagina, pagina);
    
    /*     ------------------------------------------------
     *     PÁGINA DIREITA
     *     ------------------------------------------------
     *
     *     criar nova PaginaB
     *
     *     copiar:
     *
     *         [k(m+1) ... k(2m)]
     *
     *     se não for folha:
     *         copiar os últimos m+1 filhos
     *
     *     numeroDireita ← ALOCAR_PAGINA(novaPagina)
     */

    PaginaB novaPagina;
    pagina_inicializar(&novaPagina, pagina->folha);

    novaPagina.quantidade = ORDEM;
    for(int i = 0; i < ORDEM; i++){
        novaPagina.chaves[i] = chavesTemp[ORDEM + 1 + i];
        novaPagina.offsets_dados[i] = offsetTemp[ORDEM + 1 + i];
    }

    if(!novaPagina.folha){
        for(int i = 0; i <= ORDEM; i++){
            novaPagina.filhos[i] = filhosTemp[ORDEM + 1 +i];
        }
    }

    int numero_direita = btree_alocar_pagina(arvore, &novaPagina);
    
    /*     ------------------------------------------------
     *     RETORNO PARA O PAI
     *     ------------------------------------------------
     *
     *     resultado.promoveu ← verdadeiro
     *     resultado.chave ← chave central
     *     resultado.offset_dados ← offset da chave central
     *     resultado.nova_pagina_direita ← numeroDireita
     *
     *     retornar resultado
     *
     * IMPORTANTE:
     *
     * A página original é reaproveitada como lado esquerdo.
     * Por isso só precisamos retornar ao pai o número da
     * NOVA página direita.
     */

    resultado.promoveu = true;
    resultado.chave = chavesTemp[ORDEM];
    resultado.offset_dados = offsetTemp[ORDEM];
    resultado.nova_pagina_direita = numero_direita;

    return resultado;
}

/* ============================================================
 * INSERÇÃO RECURSIVA
 * ============================================================ */

static Promocao inserir_recursivo(
    ArvoreB *arvore,
    int numero_pagina,
    int chave,
    int64_t offset_dados
)
{
    Promocao resultado = {
        .promoveu = false,
        .chave = 0,
        .offset_dados = -1,
        .nova_pagina_direita = PAGINA_NULA
    };

    /*
     * PSEUDOCÓDIGO:
     *
     * INSERIR_RECURSIVO(numeroPagina, chave, offset)
     *
     *     pagina ← LER_PAGINA(numeroPagina)
     *
     *     posicao ← ENCONTRAR_POSICAO(pagina, chave)
     */

    PaginaB pagina;
    btree_ler_pagina(arvore, numero_pagina, &pagina);
    int posicao = encontrar_posicao(&pagina, chave);
    
    /*     ------------------------------------------------
     *     1. CHAVE DUPLICADA
     *     ------------------------------------------------
     *
     *     se posicao < pagina.quantidade
     *        e pagina.chaves[posicao] = chave
     *
     *         retornar "sem promoção"
     */

    if(posicao < pagina.quantidade && pagina.chaves[posicao] == chave){
        return resultado;
    }
    
    /*     ------------------------------------------------
     *     2. PÁGINA É FOLHA
     *     ------------------------------------------------
     *
     *     se pagina.folha
     *
     *         se pagina.quantidade < MAX_CHAVES
     *
     *             INSERIR_NA_PAGINA_SEM_OVERFLOW(
     *                 pagina,
     *                 posicao,
     *                 chave,
     *                 offset,
     *                 PAGINA_NULA
     *             )
     *
     *             ESCREVER_PAGINA(numeroPagina, pagina)
     *
     *             retornar "sem promoção"
     *
     *         senão
     *
     *             retornar DIVIDIR_E_INSERIR(...)
     */

    if(pagina.folha){
        if(pagina.quantidade < MAX_CHAVES){
            inserir_na_pagina_sem_overflow(&pagina, posicao, chave, offset_dados, PAGINA_NULA);
            btree_escrever_pagina(arvore, numero_pagina, &pagina);
            return resultado;
        }else{
            return dividir_e_inserir(arvore, numero_pagina, &pagina, posicao, chave, offset_dados, PAGINA_NULA);
        }
    }

    /*     ------------------------------------------------
     *     3. PÁGINA INTERNA
     *     ------------------------------------------------
     *
     *     numeroFilho ← pagina.filhos[posicao]
     *
     *     promocao ← INSERIR_RECURSIVO(
     *                     numeroFilho,
     *                     chave,
     *                     offset
     *                 )
     */

    int numeroFilho = pagina.filhos[posicao];
    Promocao promocao = inserir_recursivo(numeroFilho, chave, offset_dados);

    /*     ------------------------------------------------
     *     4. FILHO NÃO FEZ SPLIT
     *     ------------------------------------------------
     *
     *     se promocao.promoveu = falso
     *         retornar "sem promoção"
     */

    if(!promocao.promoveu){
        return resultado;
    }

    /*     ------------------------------------------------
     *     5. FILHO FEZ SPLIT
     *     ------------------------------------------------
     *
     *     agora precisamos inserir no pai:
     *
     *         promocao.chave
     *         promocao.offset_dados
     *         promocao.nova_pagina_direita
     *
     *     encontrar a posição correta no pai
     *
     *     se pai possui espaço
     *
     *         INSERIR_NA_PAGINA_SEM_OVERFLOW(...)
     *         ESCREVER_PAGINA(...)
     *         retornar "sem promoção"
     *
     *     senão
     *
     *         retornar DIVIDIR_E_INSERIR(...)
     *
     * ----------------------------------------------------
     * VISÃO CONCEITUAL:
     *
     * descer
     *   ↓
     * inserir
     *   ↓
     * split?
     *   ↓
     * promoção sobe
     *   ↓
     * inserir no pai
     *   ↓
     * pai sofreu overflow?
     *   ↓
     * promoção continua subindo
     */

    int pos_pai = encontrar_posicao(&pagina, promocao.chave);
    if(pagina.quantidade < MAX_CHAVES){
        inserir_na_pagina_sem_overflow(&pagina, promocao.chave, promocao.offset_dados, promocao.nova_pagina_direita);
        btree_escrever_pagina(arvore, numero_pagina, &pagina);
        resultado;
    }else{
        return dividir_e_inserir(arvore, numero_pagina, &pagina, pos_pai, promocao.chave, promocao.offset_dados, promocao.nova_pagina_direita);
    }
}

/* ============================================================
 * BUSCA
 * ============================================================ */

bool btree_buscar(
    ArvoreB *arvore,
    int chave,
    int64_t *offset_dados
)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * BUSCAR(arvore, chave)
     *
     *     numeroPagina ← arvore.raiz
     *
     *     enquanto numeroPagina != PAGINA_NULA
     *
     *         pagina ← LER_PAGINA(numeroPagina)
     *
     *         posicao ← ENCONTRAR_POSICAO(
     *                        pagina,
     *                        chave
     *                    )
     *
     *         se posicao < pagina.quantidade
     *            e pagina.chaves[posicao] = chave
     *
     *             offset_dados ←
     *                 pagina.offsets_dados[posicao]
     *
     *             retornar verdadeiro
     *
     *         se pagina.folha
     *             retornar falso
     *
     *         numeroPagina ← pagina.filhos[posicao]
     *
     *     retornar falso
     *
     * ----------------------------------------------------
     * EXEMPLO:
     *
     * raiz:
     *
     * [30 | 60]
     *
     * buscar 50
     *
     * 30 < 50 < 60
     *
     * então:
     *
     * seguir filhos[1]
     */

    int numero_pagina = arvore->cabecalho.raiz;
    while(numero_pagina != PAGINA_NULA){
        PaginaB pagina;
        btree_ler_pagina(arvore, numero_pagina, &pagina);
        int posicao = encontrar_posicao(&pagina, chave);

        if(posicao < pagina.quantidade && pagina.chaves[posicao] == chave){
            *offset_dados = pagina.offsets_dados[posicao];
            return true;
        }

        if(pagina.folha){
            return false;
        }

        numero_pagina = pagina.filhos[posicao];
    }

    return false;
}

/* ============================================================
 * INSERÇÃO PÚBLICA
 * ============================================================ */

bool btree_inserir(
    ArvoreB *arvore,
    int chave,
    int64_t offset_dados
)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * INSERIR(arvore, chave, offset)
     *
     *     ------------------------------------------------
     *     CASO 1 — ÁRVORE VAZIA
     *     ------------------------------------------------
     *
     *     se raiz = PAGINA_NULA
     *
     *         criar pagina folha
     *
     *         pagina.quantidade ← 1
     *         pagina.chaves[0] ← chave
     *         pagina.offsets_dados[0] ← offset
     *
     *         numero ← ALOCAR_PAGINA(pagina)
     *
     *         arvore.raiz ← numero
     *         salvar cabeçalho
     *
     *         retornar verdadeiro
     */

    
    if(arvore->cabecalho.raiz == PAGINA_NULA){
        PaginaB pagina;
        pagina_inicializar(&pagina, true);
        pagina.quantidade = 1;
        pagina.chaves[0] = chave;
        pagina.offsets_dados[0] = offset_dados;

        int numero = btree_alocar_pagina(arvore, &pagina);
        arvore->cabecalho.raiz = numero;

        fseek(arvore->arquivo, 0, SEEK_SET);
        fwrite(&arvore->cabecalho, sizeof(CabecalhoIndice), 1, arvore->arquivo);
        fflush(arvore->arquivo);

        return true;
    }
    
    /*     ------------------------------------------------
     *     CASO 2 — ÁRVORE NÃO VAZIA
     *     ------------------------------------------------
     *
     *     raizAntiga ← arvore.raiz
     *
     *     promocao ← INSERIR_RECURSIVO(
     *                     raizAntiga,
     *                     chave,
     *                     offset
     *                 )
     *
     *     se promocao.promoveu = falso
     *         retornar verdadeiro
     */

    int raiz_antiga = arvore->cabecalho.raiz;
    Promocao promocao = inserir_recursivo(arvore, raiz_antiga, chave, offset_dados);

    if(!promocao.promoveu){
        return true;
    }
    
    /*     ------------------------------------------------
     *     SPLIT DA RAIZ
     *     ------------------------------------------------
     *
     *     criar novaRaiz
     *
     *     novaRaiz.folha ← falso
     *     novaRaiz.quantidade ← 1
     *
     *     novaRaiz.chaves[0]
     *         ← promocao.chave
     *
     *     novaRaiz.offsets_dados[0]
     *         ← promocao.offset_dados
     *
     *     novaRaiz.filhos[0]
     *         ← raizAntiga
     *
     *     novaRaiz.filhos[1]
     *         ← promocao.nova_pagina_direita
     *
     *     numeroNovaRaiz ← ALOCAR_PAGINA(novaRaiz)
     *
     *     arvore.raiz ← numeroNovaRaiz
     *
     *     salvar cabeçalho
     *
     *     retornar verdadeiro
     *
     * ----------------------------------------------------
     * IMPORTANTE:
     *
     * A altura da Árvore B só aumenta quando a raiz sofre split.
     */

    PaginaB nova_raiz;
    pagina_inicializar(&nova_raiz, false);

    nova_raiz.folha = false;
    nova_raiz.quantidade = 1;

    nova_raiz.filhos[0] = promocao.chave;
    nova_raiz.offsets_dados[0] = promocao.offset_dados;

    nova_raiz.filhos[0] = raiz_antiga;
    nova_raiz.filhos[1] = promocao.nova_pagina_direita;

    int numero_nova_raiz = btree_alocar_pagina(arvore, &nova_raiz);
    arvore->cabecalho.raiz = numero_nova_raiz;

    fseek(arvore->arquivo, 0, SEEK_SET);
    fwrite(&arvore->cabecalho, sizeof(CabecalhoIndice), 1, arvore->arquivo);
    fflush(arvore->arquivo);

    return true;
}

/* ============================================================
 * REMOÇÃO
 * ============================================================ */

bool btree_remover(
    ArvoreB *arvore,
    int chave
)
{
    /*
     * PSEUDOCÓDIGO GERAL:
     *
     * REMOVER(arvore, chave)
     *
     *     localizar página que contém a chave
     *
     *     se chave não existe
     *         retornar falso
     */

    
    
    /*     ------------------------------------------------
     *     CASO A — CHAVE ESTÁ EM FOLHA
     *     ------------------------------------------------
     *
     *     remover chave da página
     *
     *     se página continua com pelo menos m chaves
     *         gravar página
     *         retornar verdadeiro
     *
     *     senão
     *         TRATAR_UNDERFLOW(pagina)
     */


    
    /*     ------------------------------------------------
     *     CASO B — CHAVE ESTÁ EM PÁGINA INTERNA
     *     ------------------------------------------------
     *
     *     escolher:
     *
     *         predecessor
     *         OU
     *         sucessor
     *
     *     substituir chave interna
     *         pela chave escolhida
     *
     *     remover essa chave da folha
     *
     *     tratar eventual underflow
     */


    
    /* ----------------------------------------------------
     * TRATAMENTO DE UNDERFLOW:
     *
     *     se irmão esquerdo existe
     *        e possui mais que m chaves
     *
     *         REDISTRIBUIR_COM_ESQUERDO()
     *
     *     senão se irmão direito existe
     *        e possui mais que m chaves
     *
     *         REDISTRIBUIR_COM_DIREITO()
     *
     *     senão
     *
     *         CONCATENAR_COM_IRMAO()
     *
     *     se o pai entrar em underflow
     *         propagar correção para cima
     */

    
    
    /* ----------------------------------------------------
     * CASO ESPECIAL DA RAIZ:
     *
     *     se raiz possui 0 chaves
     *
     *         se possui 1 filho
     *             único filho torna-se nova raiz
     *
     *         senão
     *             árvore torna-se vazia
     *
     * OBSERVAÇÃO:
     *
     * A implementação da remoção foi deixada como continuação
     * para o Trabalho Prático.
     */
}

/* ============================================================
 * IMPRESSÃO
 * ============================================================ */

static void imprimir_recursivo(
    ArvoreB *arvore,
    int numero_pagina,
    int nivel
)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * IMPRIMIR_RECURSIVO(numeroPagina, nivel)
     *
     *     se numeroPagina = PAGINA_NULA
     *         retornar
     *
     *     pagina ← LER_PAGINA(numeroPagina)
     *
     *     imprimir indentação proporcional ao nível
     *     imprimir número da página
     *     imprimir suas chaves
     *
     *     se pagina não é folha
     *
     *         para i de 0 até pagina.quantidade
     *
     *             IMPRIMIR_RECURSIVO(
     *                 pagina.filhos[i],
     *                 nivel + 1
     *             )
     */

    if (numero_pagina == PAGINA_NULA) {
        return;
    }

    PaginaB pagina;

    if (!btree_ler_pagina(arvore, numero_pagina, &pagina)) {
        return;
    }

    for (int i = 0; i < nivel; i++) {
        printf("  ");
    }

    printf("Pagina %d: [", numero_pagina);

    for (int i = 0; i < pagina.quantidade; i++) {
        if (i > 0) {
            printf(" | ");
        }

        printf("%d", pagina.chaves[i]);
    }

    printf("]");

    if (pagina.folha) {
        printf(" (folha)");
    }

    printf("\n");

    if (!pagina.folha) {
        for (int i = 0; i <= pagina.quantidade; i++) {
            imprimir_recursivo(
                arvore,
                pagina.filhos[i],
                nivel + 1
            );
        }
    }
}

void btree_imprimir(ArvoreB *arvore)
{
    /*
     * PSEUDOCÓDIGO:
     *
     * IMPRIMIR_ARVORE(arvore)
     *
     *     se raiz = PAGINA_NULA
     *         imprimir "árvore vazia"
     *         retornar
     *
     *     IMPRIMIR_RECURSIVO(
     *         raiz,
     *         nível 0
     *     )
     */

    if (arvore->cabecalho.raiz == PAGINA_NULA) {
        printf("(arvore vazia)\n");
        return;
    }

    imprimir_recursivo(
        arvore,
        arvore->cabecalho.raiz,
        0
    );
}