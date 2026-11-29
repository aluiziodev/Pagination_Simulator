# Simulador de paginação - decisões de implementação e resultados

Comparamos sete políticas de substituição de páginas em 35 execuções. No traço de Silberschatz, todas reduziram as faltas ao passar de três para quatro frames. No traço de Belady, FIFO, Clock e MFU passaram de 9 para 10 faltas. O traço com escritas mostrou outra diferença entre políticas: LRU e NRU tiveram a mesma quantidade de faltas e evicções, mas o NRU escreveu uma página a menos em disco.

## Organização do simulador

O programa usa C++17 e separa a leitura do traço, a simulação e a apresentação. Essa divisão permite comparar as políticas mantendo as mesmas regras de carga e a mesma contagem de métricas nos modos padrão, verbose e visual.

| Estrutura | Representação e função |
|---|---|
| `Trace` | Vetor de referências na ordem do arquivo. Cada `Reference` contém o identificador da página e o tipo de acesso. O traço completo em memória permite ao Ótimo consultar referências futuras. |
| `Frames` | Vetor com uma posição por frame. O índice identifica o frame físico e cada posição comporta uma página. Um valor opcional distingue uma vaga da página de identificador zero. |
| `ResidentPage` | Armazena o identificador da página, os passos da carga e do último acesso, a frequência desde a carga e os bits de referência (R) e modificação (M). |
| `Engine` e `Policy` | O motor processa uma referência por passo. Cada política é uma estrutura própria. Um `std::variant` guarda a política selecionada e o motor usa `std::visit` para pedir o índice da vítima. |
| `StepResult` e `Metrics` | O resultado do passo registra referência, frame, acerto ou falta e, em caso de substituição, página removida e escrita em disco. Esse registro alimenta os contadores e a saída. |

Em um acerto, o motor atualiza o último acesso, incrementa a frequência e liga R. Uma escrita liga M, que permanece ativo até a remoção da página. Em uma falta, o motor ocupa o menor frame livre. Se a memória estiver cheia, a nova página ocupa o frame da vítima. Cada carga inicia a frequência em 1, inclusive quando uma página retorna à memória. [Tipos compartilhados](../src/core/contracts.hpp) e [motor](../src/core/engine.cpp).

| Política | Escolha da vítima |
|---|---|
| FIFO | Menor instante de carga. Um acerto preserva a ordem de chegada. |
| LRU | Menor instante do último acesso. |
| Ótimo | Próximo uso mais distante. Uma página sem uso futuro tem prioridade para remoção. |
| Clock | O ponteiro circular começa no frame 0 e se move durante a escolha da vítima. Ao encontrar R ligado, limpa o bit e avança. Substitui a primeira página com R desligado e avança uma posição. |
| NRU | Menor classe dada por `2 × R + M`. Após cada quarta referência, o simulador limpa R de todas as páginas. |
| LFU | Menor frequência desde a carga. |
| MFU | Maior frequência desde a carga. |

Quando o critério produz candidatos empatados, a carga mais antiga decide. No Clock, a própria varredura circular determina a vítima. O modo verbose exibe os frames após cada acesso. Para permitir a navegação para trás, o modo visual guarda os frames, as métricas e o resultado de cada passo visitado. O histórico ocupa memória proporcional ao número de passos registrados multiplicado pelo número de frames. [Políticas](../src/policies/policies.cpp) e [modo visual](../src/cli/output.cpp).

## Experimentos de leitura

Cada célula indica o número de faltas. Silberschatz contém 20 referências e Belady contém 12. A taxa é o número de faltas dividido pelo total de referências, em porcentagem. Nestes cenários, todos os frames chegam a ser ocupados, então as evicções correspondem às faltas menos o número de frames. Todas as execuções desta tabela tiveram zero escritas em disco.

| Política | Silberschatz · 3 frames | Silberschatz · 4 frames | Belady · 3 frames | Belady · 4 frames |
|---|---:|---:|---:|---:|
| FIFO | 15 | 10 | 9 | 10 |
| LRU | 12 | 8 | 10 | 8 |
| Ótimo | 9 | 8 | 7 | 6 |
| Clock | 14 | 9 | 9 | 10 |
| NRU | 10 | 9 | 10 | 6 |
| LFU | 13 | 9 | 10 | 8 |
| MFU | 15 | 12 | 9 | 10 |

### Por que aparece a anomalia de Belady

No FIFO com três frames, a referência à página 5 no passo 7 deixa a memória em `[5, 1, 2]`. Os acessos seguintes a 1 e 2 são acertos, e a página 5 permanece até seu reuso no passo 12. Com quatro frames, os passos 5 e 6 acertam as páginas 1 e 2 sem renovar sua ordem de chegada. No passo 7, a entrada de 5 remove justamente a página 1. O acesso seguinte a 1 remove 2, e a sequência termina com seis faltas consecutivas. A memória maior economiza duas faltas nos passos 5 e 6, mas perde três acertos nos passos 8, 9 e 12. O saldo é uma falta adicional.

Neste traço, Clock e MFU escolhem as mesmas vítimas que FIFO em ambas as capacidades. No Clock com quatro frames, a primeira volta do ponteiro limpa os quatro bits R e retorna ao frame da página 1. No MFU, as páginas 1 e 2 chegam ao passo 7 com frequência 2. O desempate por carga remove 1, e no passo seguinte 2 tem a maior frequência. Essas escolhas dependem do histórico de cada execução. Ao acrescentar um frame, essas políticas podem perder uma página que permaneceria na memória menor.

LRU preserva a inclusão: as três páginas mais recentes também estão entre as quatro mais recentes. Para o Ótimo, uma capacidade adicional sempre permite reproduzir uma execução com menos frames, logo o mínimo possível de faltas não aumenta. NRU e LFU também reduziram as faltas neste experimento.

### Efeito da localidade temporal

Em Silberschatz, os passos 9 a 13 acessam `2, 3, 0, 3, 2`. Com três frames, LRU mantém o trio após o passo 11 e acerta os dois reusos seguintes. A política aproveita a tendência de uma página recentemente acessada voltar a aparecer. No traço completo, LRU cai de 12 para 8 faltas com o quarto frame, enquanto FIFO cai de 15 para 10. No caso de referência do enunciado, LRU com três frames termina com 60% de faltas, 9 evicções e páginas finais `[1, 0, 7]`, em ordem de frame.

## Experimento com escritas

O traço contém dez referências e foi executado com três frames. Cada evicção de uma página com M ligado conta uma escrita. Páginas modificadas ainda residentes ao final permanecem fora dessa contagem.

| Política | Faltas | Taxa de faltas | Evicções | Escritas em disco |
|---|---:|---:|---:|---:|
| FIFO | 6 | 60% | 3 | 3 |
| LRU | 9 | 90% | 6 | 3 |
| Ótimo | 6 | 60% | 3 | 3 |
| Clock | 8 | 80% | 5 | 3 |
| NRU | 9 | 90% | 6 | 2 |
| LFU | 8 | 80% | 5 | 2 |
| MFU | 6 | 60% | 3 | 3 |

No NRU, a primeira limpeza periódica de R ocorre após o passo 4. Entre as três residentes, a página 2 é a única limpa e passa à classe 0. O algoritmo a remove no passo 5 sem escrever em disco. As duas escritas ocorrem nos passos 6 e 7, ao remover as páginas modificadas 1 e 3. O resultado ilustra por que a contagem de faltas, isoladamente, é insuficiente para comparar o tráfego de escrita.

## Reprodução

Na raiz do projeto, os comandos abaixo compilam o simulador e executam os 35 cenários. Os valores para os quais o enunciado fornece gabarito coincidiram com as medições.

```sh
make
for politica in fifo lru opt clock nru lfu mfu; do
    for traco in silberschatz2001 belady; do
        for frames in 3 4; do
            echo "$traco — $politica, $frames frames"
            ./pager --algo "$politica" --frames "$frames" --trace "trace/$traco.trace"
        done
    done
    echo "escritas — $politica, 3 frames"
    ./pager --algo "$politica" --frames 3 --trace trace/escritas.trace
done
```

Para acompanhar as escolhas de vítimas discutidas acima, acrescente `--verbose` a uma execução. As instruções para navegação interativa estão no [README](../README.md).
