# CPlus — geração de quádruplas do TP2

Compilador didático com Flex/Bison: análise léxica, sintática e semântica e geração
de quádruplas. Não executa o código gerado.

## Escopo

O modo normal traduz var global/local, inicializadores, atribuições, expressões
aritméticas/relacionais/lógicas, if/else, while, for com intervalo e step,
guard, expressões match, funções, chamadas e return.
Preserva os nomes e a sintaxe do TP1, sem anotações de tipo.

O intervalo do for inclui os extremos e o passo padrão vale 1. Guard retorna
quando sua condição é falsa. Match avalia o seletor uma vez e produz o valor
do primeiro caso correspondente ou do default.

`&&` e `||` avaliam ambos os operandos, sem curto-circuito. Não há otimização,
prova de retorno em todos os caminhos, AST, interpretador ou código de máquina.

## Compilar, rodar e testar

Dependências: GCC com C11, Flex, Bison, GNU Make 4.3 ou superior e Bash.
No Windows, abra Ubuntu/WSL com `wsl -d Ubuntu` e execute:

```bash
cd /mnt/c/Compartilhado/College_Current/Compiladores/Trabalho
make
make test
./cplus tests/ir/precedencia.cplus
./cplus tests/ir/while.cplus
./cplus tests/ir/chamadas.cplus
./cplus tests/ir/guard.cplus
./cplus tests/ir/for.cplus
./cplus tests/ir/match.cplus
```

No Linux, entre na pasta do projeto e use os mesmos comandos. O executável
construído no WSL é Linux e deve ser executado nesse ambiente.

```bash
./cplus --syntax codigosExemplos/versaoCompleta.cplus
./cplus --tokens codigosExemplos/sintaxeMinima.cplus
CPLUS_TRACE=1 ./cplus tests/ir/precedencia.cplus
./cplus --help
```

O modo normal verifica e imprime `No | op | arg1 | arg2 | result`. `--syntax`
verifica apenas léxico/sintaxe; `--tokens` lista tokens. A análise para no primeiro
erro e não imprime quádruplas de programas rejeitados.

| Saída | Significado |
| --- | --- |
| 0 | Sucesso |
| 1 | Erro léxico |
| 2 | Erro sintático |
| 3 | Erro de arquivo ou memória |
| 4 | Erro semântico |

## Organização e entrega

- `src/lexer.l`: tokens e atributos.
- `src/parser.y`: gramática e ações, incluindo os desvios de if/while.
- `src/symbols.c/.h`: declarações, escopos, parâmetros e retornos.
- `src/types.c/.h`: restrições de tipo, sem conversões implícitas.
- `src/ir.c/.h`: expressões, chamadas e vetores de quádruplas.
- `src/main.c` e `src/support.h`: entrada, modos e resultado da análise.
- `tests/run_tests.sh`: testes Bash, chamados por `make test`.

Entregar `src/`, `Makefile`, este README, `regras_semanticas_pratica4.md`, `tests/`
e `codigosExemplos/`. O diário é material de estudo adicional. Não são necessários
`build/`, `tmp/`, `.vscode/`, executáveis ou PDFs antigos.

Os exemplos em `tests/ir/` mostram os programas e suas quádruplas esperadas.
O exemplo histórico `versaoCompleta.cplus` passa em `--syntax` e apresenta
incompatibilidade entre string e número no modo normal.

As regras e a convenção da IR estão em [regras_semanticas_pratica4.md](regras_semanticas_pratica4.md).
O capítulo 39 do [diário](diario_aprendizado.md) acompanha as ações do parser
e explica o caminho de execução de cada construção nas quádruplas.
