# Plano da Prática IV — redução de escopo

Estado: versão reduzida implementada após autorização do usuário. O objetivo é
uma entrega didática com o subconjunto do README, sem antecipar o TP2.

## Etapas realizadas

1. Preservar o lexer e o reconhecimento do TP1. No modo normal, rejeitar for,
   guard e match; no modo --syntax, continuar reconhecendo essas construções.
2. Simplificar símbolos para uma lista com nível e visibilidade, removendo a
   segunda lista de objetos de escopo.
3. Manter as relações necessárias de tipos e remover TypeList: Arguments já
   carrega tipo e lugar. Conferir argumentos diretamente em ir_call.
4. Trocar fragmentos de código por emissão direta em vetores. Expressões carregam
   só tipo e lugar. Globais e funções usam vetores separados para apresentação.
5. Posicionar desvios com ações intermediárias. Gerar &&/|| como operadores
   comuns. Retirar geradores de for/guard/match e a falha de caminho sem retorno.
6. Atualizar exemplos, referências da IR, README, regras e diário. Manter Makefile
   e testes Bash sem acrescentar dependências à entrega.

## Limites e validação

O enunciado não dispensa expressamente construções do TP1. A entrega é agora um
subconjunto documentado, conforme solicitado; não presumimos aprovação do professor.
Sem conversões implícitas, recuperação de múltiplos erros, otimizações ou executor.

Compilação sem avisos/conflitos Bison; 68 verificações permanentes aprovadas,
incluindo quatro referências de IR. Comparação de 68 execuções anteriores do
TP1 em --syntax/--tokens. Verificação adicional de memória, crescimento dos vetores,
escopos irmãos, globais após funções e condição de while com chamada.

O capítulo 36 do diário explica esta versão. PDFs anteriores são históricos.
