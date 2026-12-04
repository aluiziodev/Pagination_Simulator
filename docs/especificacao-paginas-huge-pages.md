# Especificação: benchmark de Huge Pages

## Objetivo do trabalho

O trabalho prático pede executar um teste usando páginas normais e Huge Pages e imprimir os tempos de execução para apresentar a comparação. O foco desta extensão é, portanto, um benchmark que acessa memória real do processo e compara os dois modos. A simulação de substituição de páginas e a escolha de algoritmos FIFO/LRU/etc. não fazem parte desta extensão.

O tempo medido deve ser do workload de memória. Cronometrar a leitura de um arquivo de traço ou a execução do motor do simulador mediria principalmente o processamento do simulador, não o efeito do tamanho das páginas.

## Conceitos usados pelo benchmark

- **Buffer:** região real de memória que o programa reserva e acessa durante o teste.
- **Endereço/offset:** posição dentro do buffer que o workload vai ler ou escrever.
- **Página normal:** unidade menor de memória virtual. Usar 4 KiB como tamanho inicial configurável.
- **Huge Page:** unidade maior que cobre várias páginas normais. Usar 2 MiB como tamanho inicial configurável. Tamanhos disponíveis dependem da arquitetura e do kernel.
- **TLB:** cache de traduções de endereço virtual para físico dentro do processador. Uma entrada para uma página maior cobre uma região maior, podendo reduzir misses de TLB.

Em uma configuração comum de 4 KiB e 2 MiB, uma Huge Page cobre 512 páginas normais. O programa não carrega um arquivo de dados por página: ele reserva um buffer, e o workload lê ou modifica posições desse buffer. O sistema operacional associa a região a páginas físicas sob demanda, quando ela é acessada pela primeira vez.

## O que muda entre os modos

O mesmo código deve executar o mesmo workload sobre o mesmo tamanho de buffer:

- **Normal:** solicitar ao kernel que a região use páginas normais.
- **Huge:** solicitar ao kernel Transparent Huge Pages (THP), ou usar HugeTLB explícito se o ambiente tiver páginas reservadas.

No Linux, uma implementação prática pode criar a região com `mmap` e orientar o kernel com `madvise(MADV_NOHUGEPAGE)` no caso normal e `madvise(MADV_HUGEPAGE)` no caso huge. `MADV_HUGEPAGE` é uma solicitação, não uma garantia: o kernel pode não atender. O benchmark precisa verificar quantos bytes foram realmente mapeados como huge pages e identificar uma execução sem Huge Pages efetivas como inválida para a comparação. [Manual Linux de `madvise`](https://man7.org/linux/man-pages/man2/madvise.2.html)

HugeTLB explícito é uma alternativa mais controlada, mas exige que o sistema tenha Huge Pages reservadas e que o mapeamento respeite tamanho e alinhamento. O programa deve registrar qual mecanismo usou; não misturar resultados THP e HugeTLB como se fossem a mesma configuração.

## Workload

O benchmark deve tocar o buffer de verdade. O workload é uma sequência reproduzível de operações, gerada pelo programa ou carregada de configuração:

```text
# offset tipo bytes
0x1000 R 8
0x2000 R 8
0x2010 W 4
```

`offset` é uma posição em bytes dentro do buffer; `R` é leitura, `W` é escrita e `bytes` é o tamanho do acesso. Para o teste de performance, o workload pode ser implementado diretamente como loops sobre o buffer em vez de lido de arquivo dentro da região cronometrada. Valores podem ser inicializados de maneira determinística para impedir que o compilador elimine o trabalho.

Preparar ao menos estes padrões:

1. **Sequencial:** percorrer os dados em ordem.
2. **Um acesso por página normal:** visitar posições separadas por 4 KiB para criar pressão no TLB.
3. **Localizado:** repetir acessos dentro de uma região pequena.
4. **Esparso:** tocar poucas posições dentro de várias regiões grandes.

Usar a mesma sequência, quantidade de operações, tamanho do buffer e semente nos modos normal e huge. O padrão sequencial pode ser dominado pela largura de banda; o de um acesso por página normal ajuda a observar efeito de TLB. Os resultados dependem do workload e huge pages não precisam ser mais rápidas em todos os padrões.

## Tempo e protocolo de medição

1. Reservar a região e aplicar a configuração normal ou huge.
2. Tocar a região necessária para materializar as páginas e verificar o uso efetivo de Huge Pages.
3. Fazer aquecimento fora das repetições cronometradas.
4. Executar exatamente o mesmo loop várias vezes, medindo com relógio monotônico.
5. Reportar mediana e dispersão (ou média e desvio padrão), além do tamanho do buffer e número de repetições.
6. Medir configuração/first-touch separadamente do loop. Assim, o relatório mostra o custo de preparar as páginas e o desempenho do workload em regime estável.
7. Executar normal e huge alternadamente ou variar a ordem entre repetições para reduzir viés de aquecimento e frequência da CPU.

Calcular a diferença do loop como:

```text
ganho_percentual = (tempo_normal - tempo_huge) / tempo_normal * 100
```

Valor positivo indica que huge pages foram mais rápidas naquele teste; negativo indica que foram mais lentas. Imprimir o resultado medido mesmo quando não houver ganho. Registrar máquina, CPU e kernel usados, pois o tempo real depende do ambiente e de outras cargas do sistema. Evitar que o buffer caiba em swap; se o teste deliberadamente exceder RAM, identificar essa execução como experimento separado.

## Interação visual com o benchmark

É possível manter uma navegação visual do workload. Ela serve para inspecionar **qual acesso será feito e em que região de página cai**; ela não mede performance e não representa o estado real dos frames ou faults decididos pelo kernel.

No modo visual, mostrar a cada passo:

- número da operação;
- offset/endereço e tipo (leitura/escrita);
- tamanho do acesso;
- intervalo de página normal correspondente;
- intervalo de Huge Page correspondente;
- progresso no workload.

Comandos propostos: `a` avança uma operação, `v` volta, `f` termina a inspeção e inicia o benchmark em lote, `q` sai. O benchmark cronometrado deve recomeçar do início e executar sem interação; o tempo de digitação e redesenho da tela nunca entra na medição. A pré-visualização pode mostrar o intervalo de páginas calculado, mas não deve afirmar se o acesso real causou TLB miss ou page fault, a menos que isso seja coletado por instrumentação separada.

Uma interface proposta:

```sh
./pager --benchmark --workload sequencial --size 512MiB --repetitions 10
./pager --benchmark --workload sequencial --size 512MiB --repetitions 10 --huge
./pager --benchmark --workload sequencial --size 512MiB --repetitions 10 --visual
./pager --benchmark --workload sequencial --size 512MiB --repetitions 10 --huge --visual
```

Sem `--huge`, solicitar páginas normais. Com `--huge`, solicitar Huge Pages. A saída padrão imprime o resumo da medição; `--visual` permite inspecionar os acessos antes de iniciar a medição. O comando e os nomes das opções são proposta para a implementação.

## Saída do programa

Para cada execução, imprimir:

- modo solicitado (normal ou huge) e mecanismo de alocação;
- tamanho do buffer, workload e número de operações;
- número de repetições;
- tempo de configuração/first-touch;
- tempo do loop (mediana e dispersão);
- bytes de Huge Pages efetivamente confirmados;
- quando houver um par de medições, diferença percentual normal versus huge.

Se `--huge` foi solicitado, mas nenhuma Huge Page foi confirmada, imprimir aviso claro e não declarar o tempo como medição válida do modo huge. Contadores do TLB via `perf` podem ser adicionados como evidência opcional, mas não substituem o tempo medido pedido pelo enunciado.

## Tasks de implementação

| ID | Task | Critério de aceite | Depende de |
|---|---|---|---|
| **B1 — Configuração e CLI** | Adicionar modo benchmark, workload, tamanho do buffer, repetições e flag `--huge`; adicionar `--visual`. | Sem `--huge`, seleciona páginas normais; com `--huge`, solicita Huge Pages; argumentos inválidos são rejeitados com uso claro. | — |
| **B2 — Alocador de memória** | Reservar buffer real e configurar a região para páginas normais ou THP/HugeTLB. | Região alinhada e liberada corretamente; mecanismo e falhas são informados; pedido huge não é confundido com alocação huge confirmada. | B1 |
| **B3 — Workloads** | Implementar sequencial, acesso por página normal, localizado e esparso. | Operações são determinísticas, tocam o buffer e têm mesmas dimensões/seed entre os modos. | B1, B2 |
| **B4 — Verificação de mapeamento** | Consultar o kernel para confirmar bytes efetivamente mapeados como Huge Pages. | Modo normal confirma ausência de THP na região; modo huge reporta bytes huge; falha/fallback gera aviso e não é rotulado como comparação válida. | B2 |
| **B5 — Cronometragem** | Medir configuração/first-touch e o loop do workload. | Relógio monotônico; aquecimento e repetições; resultados têm unidade explícita e estatística de dispersão; medição não inclui I/O de trace nem interface visual. | B3, B4 |
| **B6 — Visualização** | Permitir percorrer o workload antes da execução em lote. | `a`, `v`, `f`, `q`; exibe operação e intervalos de página normal/huge; `f` inicia medição limpa do início; nenhuma espera de usuário entra no tempo. | B3 |
| **B7 — Relatório e comparação** | Imprimir tempos normal e huge e diferença percentual. | Mesmo workload, tamanho, operações e máquina; diferencia tempo de preparação e loop; identifica modo huge não confirmado; reporta resultado negativo sem mascarar. | B5 |
| **B8 — Verificação do experimento** | Repetir e validar os cenários de benchmark e visualização. | Mesmo seed reproduz operações; os dois modos executam igual número de operações; visual e não visual levam à mesma carga medida; execução sem huge confirmado é sinalizada. | B1–B7 |
| **B9 — Evidência opcional de TLB** | Coletar misses de TLB via ferramenta disponível no ambiente. | Ferramenta e contador são registrados; a ausência de permissão/suporte não impede o benchmark nem invalida os tempos. | B7 |

## Execução de referência

O benchmark usa mapeamentos anônimos com `madvise`. A página normal segue o tamanho informado pelo Linux. Se fornecido, `--page-size` deve coincidir com esse valor. O alinhamento e os intervalos lógicos de Huge Page usam 2 MiB por padrão e podem ser ajustados com `--huge-page-size`. O kernel decide a cobertura física. O relatório consulta `AnonHugePages` e `Swap` em `/proc/self/smaps` apenas para a região do buffer, após o primeiro toque e após as repetições. A comparação exige cobertura huge positiva nas duas consultas do modo huge, zero no normal e ausência de swap em ambos.

```sh
./pager --benchmark --compare --workload pagina --size 32MiB --repetitions 11 --tlb
```

Em um AMD Ryzen 5 7535HS, x86_64, Linux 5.15.0-91-generic, cada passagem fez 8.192 operações com semente 1 e página normal de 4 KiB. Os dois modos produziram o mesmo checksum e registraram zero bytes em swap.

| Modo | THP confirmada no início e no fim | Preparação | Loop mediano | Mínimo–máximo |
|---|---:|---:|---:|---:|
| Normal | 0 bytes | 8.778.846 ns | 133.508 ns | 121.156–165.147 ns |
| Huge | 33.554.432 bytes | 3.276.023 ns | 122.027 ns | 110.426–158.234 ns |

Nessa execução, o tempo mediano do loop caiu 8,60%. A tentativa de coletar `dTLB-load-misses:u` via `perf_event_open` retornou permissão negada nos dois modos. A coleta opcional ocorre após todas as repetições cronometradas.

## Limites e decisões a confirmar

- O enunciado não define tamanho da Huge Page, workload, tamanho do buffer, número de repetições ou forma de habilitar huge pages; registrar os valores escolhidos e confirmar com o professor quando possível.
- THP solicitada via `madvise` pode ser ignorada pelo kernel; verificar a região antes de interpretar o tempo.
- HugeTLB explícito pode exigir configuração administrativa. Se não houver Huge Pages disponíveis no laboratório, o programa deve explicar que não conseguiu executar o modo huge.
- O benchmark mostra o efeito no workload e máquina usados. Não implica que huge pages sempre melhoram desempenho.

## Referências técnicas

- [Linux kernel: Transparent Hugepage Support](https://docs.kernel.org/admin-guide/mm/transhuge.html) — solicitação, alocação, fallback e configuração de THP.
- [Linux kernel: HugeTLB Pages](https://docs.kernel.org/admin-guide/mm/hugetlbpage.html) — tamanhos e configuração de huge pages explícitas.
- [`madvise(2)`](https://man7.org/linux/man-pages/man2/madvise.2.html) — `MADV_HUGEPAGE` e `MADV_NOHUGEPAGE`.
