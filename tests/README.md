# Testes da interface

Execute `sh tests/run_cli_tests.sh` na raiz do projeto. Os testes verificam a
formatação do resumo e do modo verbose, além da navegação do modo visual.

`support/policy_stubs.cpp` fornece políticas simplificadas somente para estes
testes da interface. O Makefile do programa usa apenas `src/` e não vincula esse
arquivo. A validação dos sete algoritmos reais ocorre na integração I2 e D3.4.
