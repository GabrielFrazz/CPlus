#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
compiler=${1:-./cplus}
total=0
failures=0

# Conferir o resultado e, quando indicado, um trecho do diagnóstico.
check() {
    local expected=$1 message=$2 status=0 output
    shift 2
    output=$("$compiler" "$@" 2>&1) || status=$?
    total=$((total + 1))
    if [[ "$status" -eq "$expected" && "$output" == *"$message"* ]] &&
       [[ "$expected" -eq 0 || "$output" != *"Quadruplas:"* ]]; then
        printf 'OK   %s\n' "$*"
    else
        printf 'ERRO %s (esperado %s, recebido %s)\n%s\n' "$*" "$expected" "$status" "$output"
        failures=$((failures + 1))
    fi
}

for file in codigosExemplos/*.cplus tests/validos/*.cplus; do
    check 0 '' --syntax "$file"
    check 0 '' --tokens "$file"
done
for file in tests/invalidos_lexicos/*.cplus; do
    check 1 'Erro lexico' --syntax "$file"
    check 1 'Erro lexico' --tokens "$file"
done
for file in tests/invalidos_sintaticos/*.cplus; do
    check 2 'Erro sintatico' --syntax "$file"
done
for file in tests/semanticos/validos/*.cplus; do
    check 0 'Verificacao semantica concluida.' "$file"
done
for file in tests/semanticos/invalidos/*.cplus; do
    check 0 '' --syntax "$file"
done

check 4 "linha 2: variavel 'quantidade' nao declarada" tests/semanticos/invalidos/N01_uso_antes.cplus
check 4 "linha 3: 'x' ja declarado neste escopo (linha 2)" tests/semanticos/invalidos/N02_duplicidade.cplus
check 4 "linha 2: 'x' ja declarado neste escopo (linha 1)" tests/semanticos/invalidos/N03_parametro_local.cplus
check 4 "linha 1: 'x' ja declarado neste escopo (linha 1)" tests/semanticos/invalidos/N04_parametros_repetidos.cplus
check 4 "linha 3: variavel 'interno' nao declarada" tests/semanticos/invalidos/N05_fora_do_escopo.cplus
check 4 "linha 2: funcao 'calcularValor' nao declarada" tests/semanticos/invalidos/N06_funcao_posterior.cplus
check 4 "linha 1: variavel 'TOTAL' nao declarada" tests/semanticos/invalidos/N07_auto_inicializacao.cplus
check 4 "linha 2: variavel 'i' nao declarada" tests/semanticos/invalidos/N08_contador.cplus
check 4 "linha 2: 'calcularValor' ja declarado neste escopo (linha 1)" tests/semanticos/invalidos/N09_funcao_repetida.cplus
check 4 "linha 2: variavel 'TOTAL' nao declarada" tests/semanticos/invalidos/N10_global_posterior.cplus

check 0 'Verificacao semantica concluida.' codigosExemplos/sintaxeMinima.cplus
check 4 'incompativ' codigosExemplos/versaoCompleta.cplus
check 4 'incompativ' tests/validos/V09_literais.cplus
for file in tests/tipos/validos/*.cplus; do
    check 0 'Verificacao semantica concluida.' "$file"
done
for file in tests/tipos/invalidos/*.cplus; do
    check 4 'Erro semantico' "$file"
    check 0 '' --syntax "$file"
done

check 4 'step literal zero' tests/tipos/invalidos/step_zero.cplus

for file in tests/ir/*.cplus; do
    status=0
    output=$("$compiler" "$file" 2>&1) || status=$?
    actual=$(printf '%s\n' "$output" | sed -n '/^[0-9][0-9]* | /p')
    expected=$(sed 's/\r$//' "${file%.cplus}.expected")
    total=$((total + 1))
    if [[ "$status" -eq 0 && "$actual" == "$expected" ]]; then
        printf 'OK   IR %s\n' "$file"
    else
        printf 'ERRO IR %s\n%s\n' "$file" "$output"
        failures=$((failures + 1))
    fi
done
printf '\n%s verificacoes; %s falhas.\n' "$total" "$failures"
[ "$failures" -eq 0 ]
