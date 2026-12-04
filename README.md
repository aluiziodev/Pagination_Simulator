# Pagination_Simulator

O simulador é implementado em C17 para Linux. Para compilar, é necessário um compilador C e o GNU Make.

## Compilar

Para compilar, rode no terminal:

```sh
make
```

## Executar

```sh
./pager --algo lru --frames 3 --trace trace/silberschatz2001.trace
```

Adicione `--verbose` para ver o resultado de cada referência:

```sh
./pager --algo lru --frames 3 --trace trace/silberschatz2001.trace --verbose
```

Resultado esperado:

```sh
1  ref=7  [7 . .]  falta
2  ref=0  [7 0 .]  falta
3  ref=1  [7 0 1]  falta
4  ref=2  [2 0 1]  falta (remove 7)
5  ref=0  [2 0 1]  acerto
6  ref=3  [2 0 3]  falta (remove 1)
7  ref=0  [2 0 3]  acerto
8  ref=4  [4 0 3]  falta (remove 2)
9  ref=2  [4 0 2]  falta (remove 3)
10  ref=3  [4 3 2]  falta (remove 0)
11  ref=0  [0 3 2]  falta (remove 4)
12  ref=3  [0 3 2]  acerto
13  ref=2  [0 3 2]  acerto
14  ref=1  [1 3 2]  falta (remove 0)
15  ref=2  [1 3 2]  acerto
16  ref=0  [1 0 2]  falta (remove 3)
17  ref=1  [1 0 2]  acerto
18  ref=7  [1 0 7]  falta (remove 2)
19  ref=0  [1 0 7]  acerto
20  ref=1  [1 0 7]  acerto
Algoritmo: LRU
Frames: 3
Referências: 20
Faltas de página: 12
Taxa de faltas: 60.00%
Evicções: 9
Escritas em disco: 0
Conjunto residente final:
frame_ids: 0 1 2
page_ids: 1 0 7
```

Use `--visual` para navegar passo a passo. Pressione `a` para avançar, `v` para voltar, `f` para executar até o fim e `q` para sair.

```sh
./pager --algo lru --frames 3 --trace trace/silberschatz2001.trace --visual
```

Resultado esperado:

```sh
=== Simulação visual | LRU | passo 0/20 ===
Estado inicial: todos os frames estão vazios.

Memória física:
  frame 0 | .
  frame 1 | .
  frame 2 | .

Progresso: 0/20

Estatísticas até este passo
  Referências: 0 | Faltas: 0 | Taxa: 0.00%
  Evicções: 0 | Escritas em disco: 0

Comandos: a=avançar, v=voltar, f=executar até o fim, q=sair (teclas diretas)
```

E como descrito, é possivel navegar entre os passos utilizando as teclas

Algoritmos disponíveis: `fifo`, `lru`, `opt`, `clock`, `nru`, `lfu` e `mfu`. Outros traços disponíveis: `trace/belady.trace` e `trace/escritas.trace`.

## Extensão de huge pages

O benchmark acessa memória real no Linux. Para comparar páginas normais e Transparent Huge Pages (THP) na mesma execução, rode o comando abaixo.

```sh
./pager --benchmark --compare --workload pagina --size 32MiB --repetitions 11
```

`--benchmark` sozinho usa páginas normais, workload `sequencial`, buffer de 32 MiB, sete repetições e semente 1. Use `--huge` para medir apenas o modo THP. A comparação mantém dois buffers do tamanho escolhido em RAM e alterna qual modo executa primeiro a cada repetição.

| Workload | Acessos por passagem |
|---|---|
| `sequencial` | Visita cada byte em ordem. |
| `pagina` | Visita o primeiro byte de cada página normal. |
| `localizado` | Repete os acessos em uma janela de até uma página normal. |
| `esparso` | Visita um byte por quarto do tamanho huge configurado, em posição determinada por `--seed`. |

Para inspecionar os offsets, acrescente `--visual`. Digite um comando e pressione Enter. Use `a` e `v` para navegar, `f` para começar a medição do início e `q` para sair. Para coletar misses de leitura da TLB em uma passagem adicional, use `--tlb`.

O relatório informa o tempo de preparação, a mediana e os extremos do loop, e os bytes de THP confirmados pelo kernel. O percentual aparece quando as duas medições são válidas. Execute `make test` para rodar os testes do simulador e do benchmark (requer Python 3). Os critérios e um resultado de referência estão na [especificação de Huge Pages](docs/especificacao-paginas-huge-pages.md#execução-de-referência).
