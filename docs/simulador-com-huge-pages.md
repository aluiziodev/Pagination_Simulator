# Trabalho 2 — simulação de paginação com Huge Pages

O experimento mede quanto tempo o simulador leva para processar um traço completo quando seus frames e referências ocupam páginas normais ou Transparent Huge Pages (THP). Os dois modos chamam a mesma função `advance()` para cada referência. Uma falta simulada depende da política, do traço e do número de frames. O tamanho de página usado pelo Linux pode influenciar o tempo para calcular esse resultado.

## Como apresentar

Na raiz do projeto, execute o script de demonstração.

```sh
sh tests/demo_simulador_thp.sh
```

O script compila o programa, repete as dez linhas de `trace/escritas.trace` 131.072 vezes em um arquivo temporário e o remove ao terminar. Cada passagem processa as 1.310.720 referências como um único traço contínuo, com LRU e três frames. Repetir a sequência amplia o vetor de referências realmente lido pelo motor e mantém a ordem de leituras e escritas. Na máquina do ensaio, esse vetor ocupa 20 MiB e os três frames ocupam, juntos, 120 bytes.

Três pontos orientam a leitura da saída.

1. Confira os bytes de THP no início e no fim de cada modo e os bytes em swap.
2. Compare os dois resumos da simulação. As faltas, evicções, escritas e páginas finais devem coincidir.
3. Use `Loop (mediana)` para comparar o tempo de processar o traço. A linha `Preparação e first-touch` mede a preparação da região e a cópia dos dados separadamente.

O comando abaixo confere o gabarito oficial. Para outros cenários, troque o algoritmo, o número de frames ou o arquivo.

```sh
make
./pager --algo lru --frames 3 --trace trace/silberschatz2001.trace --compare
```

O padrão é sete repetições por modo. `--repetitions N` aceita um inteiro positivo e o script de apresentação usa 11. A comparação funciona em lote para as sete políticas. O traço oficial produz 12 faltas, 9 evicções, zero escritas e páginas finais `[1, 0, 7]`. Nessa máquina, as duas estruturas juntas ocupam apenas 440 bytes nesse caso. O kernel concedeu zero bytes de THP e o programa informou que a comparação de desempenho estava indisponível.

## O que entra no tempo

O programa lê e interpreta o arquivo uma vez. Cada modo recebe uma região anônima alinhada com espaço para o vetor de `Frame` seguido pelo vetor de `Reference`. A preparação inclui `mmap`, proteção, `madvise`, inicialização dos frames e cópia do traço. O modo normal pede `MADV_NOHUGEPAGE` e o modo huge pede `MADV_HUGEPAGE`. O relatório consulta `AnonHugePages` e `Swap` para essa região em `/proc/self/smaps`.

Cada modo faz uma passagem de aquecimento. Antes de cada passagem, o programa esvazia os frames e reinicia os contadores e o ponteiro do Clock. A cronometragem com `CLOCK_MONOTONIC` começa após esse reinício e termina quando a última referência foi processada. Leitura do arquivo, aquecimento, consulta ao kernel, validação e impressão ficam fora desse intervalo. A ordem de execução alterna entre normal primeiro e huge primeiro.

Após cada par de repetições, a comparação verifica a posição no traço, as faltas, as evicções, as escritas, o ponteiro do Clock e todos os campos de cada frame. Uma divergência encerra a execução com erro. Para um traço com referências, o programa calcula `100 × (mediana_normal − mediana_huge) / mediana_normal` quando a mediana normal é positiva e ambos os mapeamentos foram confirmados. Isso exige pedido aceito, leituras conclusivas, ausência de swap nos dois registros, zero THP no modo normal e cobertura positiva no modo huge. A cobertura pode ser parcial.

## Resultado observado

Execução do script em um AMD Ryzen 5 7535HS, x86_64, Linux 5.15.0-91-generic, com compilação padrão do projeto (`-O2`). Os valores abaixo estão em milissegundos, arredondados a três casas.

| Modo | THP no início e no fim | Preparação | Mediana do motor | Mínimo–máximo |
|---|---:|---:|---:|---:|
| Normal | 0 bytes | 12,375 ms | 11,345 ms | 11,262–11,862 ms |
| Huge | 20.971.520 bytes | 6,299 ms | 11,304 ms | 11,231–11,930 ms |

Os dois modos registraram zero bytes em swap, **1.048.577 faltas**, **1.048.574 evicções**, **393.216 escritas** e frames finais **`[1, 3, 4]`**. O ganho calculado para o motor foi **+0,36%**. A diferença entre as medianas foi de aproximadamente 41 µs nessa execução. Os intervalos se sobrepõem. Novas execuções podem produzir outro percentual ou outra cobertura.

## Alterações e verificações

| Arquivos | Alteração |
|---|---|
| `src/core/contracts.h`, `src/cli/input.c`, `src/main.c` | A configuração do simulador aceita a comparação e suas repetições. Depois da leitura habitual do traço, o programa encaminha essa opção ao medidor. |
| `src/bench/bench.h`, `src/bench/run.c` | Executam e cronometram o simulador nas duas configurações, verificam a equivalência e calculam as estatísticas. |
| `src/bench/memory.c`, `src/bench/mapping.c` e seus cabeçalhos | Reservam a região dos frames e referências, solicitam o tipo de página ao kernel e verificam a cobertura efetiva. |
| `src/cli/output.h`, `src/cli/output.c` | O relatório usa a mesma função de resumo da simulação tradicional. |
| `tests/run_simulation_tests.py` | Compara o resumo completo de cada modo com a execução tradicional nos 35 cenários do enunciado. Verifica traço vazio, ausência de THP no caso pequeno, combinações inválidas de opções e o percentual da demonstração quando há cobertura confirmada. |
| `tests/demo_simulador_thp.sh` | Gera a carga reproduzível da apresentação e executa o par de medições. |
| `README.md` e este relatório | Apresentam os comandos, o protocolo de medição e os resultados do simulador. |

A limpeza removeu os quatro padrões sintéticos de acesso, a pré-visualização desses padrões, o checksum e o contador opcional de TLB. O modo visual do trabalho original continua percorrendo as referências do arquivo de traço.

Execute `make test` para reproduzir os testes da interface e da comparação das sete políticas. Execute `sh tests/demo_simulador_thp.sh` para ver os tempos e a cobertura de THP que a máquina concedeu na sua execução.
