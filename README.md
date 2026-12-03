# Prática — Árvore B em Arquivo

Este projeto serve como ponto inicial da aula prática de **Árvore B** e também como base para o TP do mini banco de dados.

## Objetivo da aula

Implementar, nesta ordem:

1. busca em Árvore B;
2. inserção em página com espaço;
3. split de página;
4. promoção;
5. split da raiz;
6. persistência das páginas em `indice.dat`.

A remoção fica preparada como continuação do TP.

## Organização

```text
template_arvore_b_pratica/
├── include/
│   ├── banco.h
│   └── btree.h
├── src/
│   ├── banco.c
│   ├── btree.c
│   └── main.c
├── tests/
│   ├── test_infra.c
│   └── test_alunos.c
├── data/
├── Makefile
├── README.md
└── ROTEIRO_PRATICA.md
```

## Dois arquivos

```text
data/dados.dat   -> registros completos
data/indice.dat  -> páginas da Árvore B
```

### Ideia fundamental

`filhos[i]` **não contém um ponteiro de memória**. Ele contém o número da página do filho em `indice.dat`.

Exemplo:

```text
Página 0
chaves = [30 | 60]
filhos = [1, 2, 3]
```

significa:

```text
filho 0 -> Página 1
filho 1 -> Página 2
filho 2 -> Página 3
```

## Ordem utilizada

```text
m = 2
mínimo em página não-raiz = 2 chaves
máximo = 4 chaves
overflow temporário = 5 chaves
```

## Promoção e nova página direita

Quando:

```text
[10 | 20 | 30 | 40 | 50]
```

sofre split:

```text
[10 | 20]    30    [40 | 50]
```

a página original pode permanecer como a esquerda. A recursão precisa informar ao pai apenas:

```text
chavePromovida = 30
novaPaginaDireita = número da nova página [40 | 50]
```

Por isso existe `Promocao.nova_pagina_direita`.

## TODOs

Os principais estão em `src/btree.c`:

```text
TODO 1 -> encontrar posição
TODO 5 -> busca
TODO 2 -> inserção em página com espaço
TODO 3 -> split
TODO 4 -> inserção recursiva
TODO 6 -> criação/alteração da raiz
```

## Compilar

```bash
make
./mini_banco
```

## Verificar infraestrutura fornecida

```bash
make test-infra
```

Esse teste deve passar antes da implementação da Árvore B.