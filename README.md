# CPlus

Compilador didático em C11, com Flex e Bison. Traduz programas CPlus para quádruplas e para o Assembly da máquina hipotética da disciplina.

```sh
make
./cplus codigosExemplos/parte2/aritmetica.cplus
cat codigosExemplos/parte2/aritmetica.quad
cat codigosExemplos/parte2/aritmetica.asm
make test
```

O build usa GCC, Flex, Bison e GNU Make. Os testes usam Python 3 e sua biblioteca padrão. A compilação grava os dois arquivos ao lado do fonte. No simulador, cole o conteúdo do arquivo `.asm`, prepare o código e execute até `HALT`. A memória inicial pode ficar vazia. A célula `resultado` recebe o retorno de `iniciarPrograma()`. Para a expressão do exemplo, confira `resultado = 15`.

| Comando | Finalidade |
| --- | --- |
| `./cplus --tokens arquivo.cplus` | Mostrar linha, categoria e texto de cada token |
| `./cplus --check arquivo.cplus` | Reconhecer a sintaxe da primeira parte, inclusive literais de todos os tipos |
| `./cplus arquivo.cplus` | Validar a semântica e produzir os arquivos de saída |
| `make test` | Executar regressões e verificar o Assembly em um executor local de testes |

Os códigos de saída são 0 para sucesso, 1 para erro léxico, 2 para erro sintático, 3 para erro de uso ou de arquivo e 4 para erro semântico. Uma falha semântica mantém os artefatos da última compilação bem-sucedida.

O roteiro de estudo acompanha as decisões, os exemplos e os resultados de cada etapa. [Acompanhamento](codex/ACOMPANHAMENTO.md)
