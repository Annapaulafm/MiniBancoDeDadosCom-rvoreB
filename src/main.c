#include "../include/banco.h"
#include "../include/btree.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void limpar(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
    {
    }
}
static void texto(const char *m, char *d, size_t n)
{
    printf("%s", m);
    if (!fgets(d, (int)n, stdin))
    {
        d[0] = '\0';
        return;
    }
    d[strcspn(d, "\n")] = '\0';
}
static void inserir(ArquivoDados *dados, ArvoreB *indice)
{
    Registro r = {0};
    int64_t existente;
    printf("ID: ");
    if (scanf("%d", &r.id) != 1)
    {
        limpar();
        return;
    }
    limpar();
    if (btree_buscar(indice, r.id, &existente))
    {
        printf("ID ja cadastrado.\n");
        return;
    }
    texto("Nome: ", r.nome, sizeof(r.nome));
    texto("Curso: ", r.curso, sizeof(r.curso));
    r.ativo = 1;
    int64_t off;
    if (!dados_inserir(dados, &r, &off))
    {
        printf("Erro ao gravar dados.\n");
        return;
    }
    if (!btree_inserir(indice, r.id, off))
    {
        printf("Indice ainda nao implementado: complete os TODOs da Arvore B.\n");
        return;
    }
    printf("Inserido. Offset = %" PRId64 "\n", off);
}
static void buscar(ArquivoDados *dados, ArvoreB *indice)
{
    int id;
    printf("ID: ");
    if (scanf("%d", &id) != 1)
    {
        limpar();
        return;
    }
    limpar();
    int64_t off;
    if (!btree_buscar(indice, id, &off))
    {
        printf("Nao encontrado.\n");
        return;
    }
    Registro r;
    if (!dados_ler(dados, off, &r) || !r.ativo)
    {
        printf("Registro invalido/removido.\n");
        return;
    }
    printf("ID: %d\nNome: %s\nCurso: %s\n", r.id, r.nome, r.curso);
}
int main(void)
{
    ArquivoDados dados;
    ArvoreB indice;
    if (!dados_abrir("data/dados.dat", &dados))
        return EXIT_FAILURE;
    if (!btree_abrir("data/indice.dat", &indice))
    {
        dados_fechar(&dados);
        return EXIT_FAILURE;
    }
    int op = -1;
    while (op != 0)
    {
        printf("\n=== Mini Banco de Dados ===\n1 - Inserir\n2 - Buscar por ID\n3 - Listar registros\n4 - Exibir Arvore B\n0 - Sair\nOpcao: ");
        if (scanf("%d", &op) != 1)
        {
            limpar();
            op = -1;
            continue;
        }
        limpar();
        switch (op)
        {
        case 1:
            inserir(&dados, &indice);
            break;
        case 2:
            buscar(&dados, &indice);
            break;
        case 3:
            dados_listar(&dados);
            break;
        case 4:
            btree_imprimir(&indice);
            break;
        case 0:
            break;
        default:
            printf("Opcao invalida.\n");
        }
    }
    btree_fechar(&indice);
    dados_fechar(&dados);
    return 0;
}