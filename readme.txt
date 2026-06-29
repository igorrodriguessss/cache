======================================================
GUIA DE USO: SIMULADOR DE MEMORIA CACHE
======================================================

Este simulador nao possui interface grafica (janelas ou botoes). Ele deve ser executado via linha de comando (Prompt de Comando / CMD) no Windows. Siga os passos abaixo para realizar sua simulacao:

------------------------------------------------------
PASSO 1: ABRINDO O TERMINAL
------------------------------------------------------
1. Abra a pasta onde o arquivo "cachesim.exe" e o seu arquivo de texto com os acessos (ex: "teste2.txt") estao salvos.
2. Na barra de enderecos da pasta (la em cima), clique no espaco vazio, apague o que esta escrito, digite "cmd" (sem as aspas) e aperte ENTER.
3. Uma tela preta vai se abrir. E aqui que voce vai digitar o comando.

------------------------------------------------------
PASSO 2: ENTENDENDO OS PARAMETROS
------------------------------------------------------
Para o programa funcionar, voce precisa digitar o nome dele seguido de 9 configuracoes, separadas por espaco, nesta exata ordem:

Comando base:
cachesim.exe <arq_entrada> <arq_saida> <pol_escrita> <tam_bloco> <total_blocos> <vias> <tempo_hit> <pol_subst> <tempo_mp>

Significado de cada item:
1. <arq_entrada> : Nome do arquivo de texto com os dados (ex: teste2.txt)
2. <arq_saida>   : Nome do arquivo que sera criado com os resultados (ex: relatorio.txt)
3. <pol_escrita> : 0 para Write-through ou 1 para Write-back
4. <tam_bloco>   : Tamanho do bloco em bytes (ex: 128)
5. <total_blocos>: Numero total de blocos da cache (ex: 64)
6. <vias>        : Associatividade (1 para direto; 2, 4, 8... para conjuntos)
7. <tempo_hit>   : Tempo de acerto na cache em ns (ex: 1)
8. <pol_subst>   : 0 para politica LRU ou 1 para Aleatorio
9. <tempo_mp>    : Tempo de falha/acesso a Memoria Principal em ns (ex: 50)

------------------------------------------------------
PASSO 3: EXEMPLO PRATICO
------------------------------------------------------
Para rodar uma simulacao com arquivo teste2.txt, gravando no relatorio.txt, usando Write-through (0), blocos de 128 bytes, 64 blocos totais, 4 vias, 1ns de hit, LRU (0) e 50ns de penalidade, copie e cole a linha abaixo no seu CMD e aperte ENTER:

cachesim.exe teste2.txt relatorio.txt 0 128 64 4 1 0 50

------------------------------------------------------
PASSO 4: VERIFICANDO OS RESULTADOS
------------------------------------------------------
O programa rodara silenciosamente. Apos apertar ENTER, a tela preta vai apenas pular para a proxima linha. 

Vá ate a pasta onde o programa esta salvo. Voce vera que um novo arquivo chamado "relatorio.txt" foi criado. Abra-o para ver todas as estatisticas da sua simulacao (taxa de acerto, falha, leituras e escritas).
