#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>

#define DEFAULT_LRU_TIME 4

struct cache_block {
    int valid;
    int dirty;
    int lru_time;
    uint32_t tag;
};
typedef struct cache_block CACHE_BLOCK;

struct wr_counter {
    int write;
    int read;
};
typedef struct wr_counter WR_COUNTER;

WR_COUNTER in_counter   = {0, 0};
WR_COUNTER mem_counter  = {0, 0};
WR_COUNTER hit_counter  = {0, 0};
WR_COUNTER miss_counter = {0, 0};

int isPowerOfTwo(int num) {
    if (num == 0) return 0;
    while (num != 1) {
        if (num % 2 != 0) return 0;
        num /= 2;
    }
    return 1;
}

CACHE_BLOCK **allocateCache(int sets, int set_blocks) {
    int i, j;
    CACHE_BLOCK **temp = (CACHE_BLOCK **) malloc(sets * sizeof(CACHE_BLOCK *));
    for (i = 0; i < sets; i++) {
        temp[i] = (CACHE_BLOCK *) malloc(set_blocks * sizeof(CACHE_BLOCK));
        for (j = 0; j < set_blocks; j++) {
            temp[i][j].valid    = 0;
            temp[i][j].dirty    = 0;
            temp[i][j].lru_time = DEFAULT_LRU_TIME;
            temp[i][j].tag      = 0;
        }
    }
    return temp;
}

void deallocateCache(CACHE_BLOCK **cache, int sets) {
    int i;
    for (i = 0; i < sets; i++) free(cache[i]);
    free(cache);
}

/*
 * aqui tava dando erro, dai pra arrumar foi asism:
 * acha o índice do bloco vítima no conjunto cheio
 * O loop LRU agora percorre o conjunto sem break
 * garantindo que o bloco com menor lru_time seja escolhido
 * srand() foi pra main()  chamado apenas uma vez.
 */
int findVictim(CACHE_BLOCK **cache, int set_index, int set_blocks, char *replace_pol) {
    int i, victim = 0;
    if (strcmp(replace_pol, "LRU") == 0) {
        for (i = 1; i < set_blocks; i++) {
            /* sem break: compara todos os pra achar o menor */
            if (cache[set_index][i].lru_time < cache[set_index][victim].lru_time) {
                victim = i;
            }
        }
    } else {
        victim = rand() % set_blocks;
    }
    return victim;
}


void loadBlock(CACHE_BLOCK **cache, int set_index, uint32_t tag,
               int set_blocks, char *replace_pol, int dirty_init) {
    int i, victim;

    /* procura slot inválido disponível */
    for (i = 0; i < set_blocks; i++) {
        if (cache[set_index][i].valid == 0) {
            cache[set_index][i].valid    = 1;
            cache[set_index][i].dirty    = dirty_init;
            cache[set_index][i].tag      = tag;
            cache[set_index][i].lru_time = DEFAULT_LRU_TIME;
            return;
        }
    }

    /* conjunto cheio, daí substitui */
    victim = findVictim(cache, set_index, set_blocks, replace_pol);
    if (cache[set_index][victim].dirty == 1) {
        mem_counter.write++;   /* writeback bloco sujo tem que salvar */
    }
    cache[set_index][victim].valid    = 1;
    cache[set_index][victim].dirty    = dirty_init;
    cache[set_index][victim].tag      = tag;
    cache[set_index][victim].lru_time = DEFAULT_LRU_TIME;
}

/*
 * leitura da cache
 * verifica valid == 1 junto com a tag
 * se deu falha falha: sempre carrega o bloco (read-allocate), tanto faz a politica de escrita
 */
void readCache(CACHE_BLOCK **cache, uint32_t address, int offsetBits,
               int setBits, int set_blocks, char *replace_pol) {
    int i;
    int setMask   = (1 << setBits) - 1;
    int set_index = (address >> offsetBits) & setMask;
    uint32_t tag  = (address >> offsetBits) >> setBits;

    for (i = 0; i < set_blocks; i++) {
        if (cache[set_index][i].valid == 1 && cache[set_index][i].tag == tag) {
            hit_counter.read++;
            cache[set_index][i].lru_time = DEFAULT_LRU_TIME;
            return;
        }
    }

    // falha de leitura busca bloco na memória principal e carrega na cache
    miss_counter.read++;
    mem_counter.read++;
    loadBlock(cache, set_index, tag, set_blocks, replace_pol, 0);
}

/*
 * escrita na cache.
 *
 * acerto: verifica valid == 1.
 * falha write-through escreve direto na memória, NÃO carrega bloco.
 * falha write-back  carrega bloco com dirty = 1.
 * retprna 1 em acerto, 0 em falha.
 */
int writeCache(CACHE_BLOCK **cache, uint32_t address, int setBits,
               int offsetBits, int write_pol, char *replace_pol, int set_blocks) {
    int i;
    int setMask   = (1 << setBits) - 1;
    int set_index = (address >> offsetBits) & setMask;
    uint32_t tag  = (address >> offsetBits) >> setBits;

    /* acerto de escrita ;)*/
    for (i = 0; i < set_blocks; i++) {
        if (cache[set_index][i].valid == 1 && cache[set_index][i].tag == tag) {
            cache[set_index][i].lru_time = DEFAULT_LRU_TIME;
            if (write_pol == 0) {
                mem_counter.write++;           /* writethrough atualiza memória imediatamente */
            } else {
                cache[set_index][i].dirty = 1; /* writeback marca bloco como sujo */
            }
            return 1;
        }
    }

    /* falha de escrita */
    if (write_pol == 0) {
        /* write-through + write-non-allocate:
           escreve direto na memória, bloco NÃO é carregado na cache , repito */
        mem_counter.write++;
    } else {
        /* write-back + write-allocate:
           carrega bloco da memória, marca dirty = 1 , esse deu trabalho*/
        mem_counter.read++;
        loadBlock(cache, set_index, tag, set_blocks, replace_pol, 1);
    }
    return 0;
}

/*
  flush ao fim da simulação.
 percorre toda a cache e, para cada bloco valido e sujo,
  contabliza uma escrita na mempria principal.
 */
void flushCache(CACHE_BLOCK **cache, int sets, int set_blocks) {
    int i, j;
    for (i = 0; i < sets; i++) {
        for (j = 0; j < set_blocks; j++) {
            if (cache[i][j].valid == 1 && cache[i][j].dirty == 1) {
                mem_counter.write++;
            }
        }
    }
}

void subLruTime(CACHE_BLOCK **cache, int sets, int set_blocks) {
    int i, j;
    for (i = 0; i < sets; i++) {
        for (j = 0; j < set_blocks; j++) {
            if (cache[i][j].lru_time > 0) {
                cache[i][j].lru_time--;
            }
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc != 10) {
        printf("Invalid parameters\n");
        printf("Uso: cachesim.exe <arquivo de entrada> <arquivo de saida> <politica de escrita> <tamanho do bloco> <total de blocos> <vias> <tempo de hit> <politica de substituicao> <tempo leit/escr MP>\n");
        return 1;
    }

    char in_filename[25];  strcpy(in_filename,  argv[1]);
    char out_filename[25]; strcpy(out_filename, argv[2]);
    int  write_pol  = atoi(argv[3]);
    int  block_size = atoi(argv[4]);
    int  blocks     = atoi(argv[5]);
    int  set_blocks = atoi(argv[6]);
    int  hit_time   = atoi(argv[7]);
    char replace_pol[7]; strcpy(replace_pol, argv[8]);
    int  wr_time    = atoi(argv[9]);


    if ((set_blocks < 1 || set_blocks > blocks) ||
        !isPowerOfTwo(block_size) || !isPowerOfTwo(blocks)) {
        return 1;
    } else if (set_blocks != 1 && !isPowerOfTwo(set_blocks)) {
        return 1;
    }

    //srand chamado uma única vez no início do programa
    //tava dando erro
    srand(time(NULL));

    FILE *file;
    CACHE_BLOCK **cache;
    uint32_t address;
    char operation;
    int sets, offsetBits, setBits;
    float w_hitrate, r_hitrate, total_hitrate, avg_cachetime;

    file = fopen(in_filename, "r");
    if (file == NULL) {
        printf("Erro abrindo arquivo\n");
        return 1;
    }

    sets       = blocks / set_blocks;
    cache      = allocateCache(sets, set_blocks);
    offsetBits = (int)(log(block_size) / log(2));
    setBits    = (int)(log(sets)       / log(2));

    while (fscanf(file, "%x %c", &address, &operation) > 0) {
        if (operation == 'R') {
            in_counter.read++;
            readCache(cache, address, offsetBits, setBits, set_blocks, replace_pol);
        } else if (operation == 'W') {
            in_counter.write++;
            if (writeCache(cache, address, setBits, offsetBits, write_pol, replace_pol, set_blocks)) {
                hit_counter.write++;
            } else {
                miss_counter.write++;
            }
        }
        if (strcmp(replace_pol, "LRU") == 0) {
            subLruTime(cache, sets, set_blocks);
        }
    }
    fclose(file);

    //  grava blocos sujos na memória ao fim da simulação pro flush dar certo
    flushCache(cache, sets, set_blocks);

    file = fopen(out_filename, "a");
    if (file == NULL) {
        printf("Erro abrindo arquivo\n");
        return 1;
    }

    // cabeçalho de parâmetros
    fprintf(file, "nome do arquivo: %s\n", in_filename);
    fprintf(file, "Politica de escrita: %s\n", write_pol ? "write-back" : "write-through");
    fprintf(file, "Tamanho do bloco: %d bytes\n", block_size);
    fprintf(file, "Blocos: %d\n", blocks);
    fprintf(file, "bloco por way: %d\n", set_blocks);
    fprintf(file, "Tempo para hit: %d ns\n", hit_time);
    // "Raplacement" corrigido para "Replacement"
    fprintf(file, "Politica de substituicao: %s\n",
            (strcmp(replace_pol, "LRU") == 0) ? replace_pol : "Aleatoria");
    fprintf(file, "Tempo leitura/escrita memoria principal: %d ns\n\n", wr_time);

    //  proteção  divisão por zero
    int total_hits   = hit_counter.write  + hit_counter.read;
    int total_misses = miss_counter.write + miss_counter.read;

    w_hitrate = (in_counter.write > 0)
                ? (float) hit_counter.write / in_counter.write : 0.0f;
    r_hitrate = (in_counter.read  > 0)
                ? (float) hit_counter.read  / in_counter.read  : 0.0f;
    total_hitrate = (total_hits + total_misses > 0)
                    ? (float) total_hits / (total_hits + total_misses) : 0.0f;

    //tabela de resultados
    fprintf(file, "Operacoes |   escritas  |   leituras   |   total   |\n");
    fprintf(file, "%*s |  %7d  |  %7d  |  %7d  |\n", 10, "Cache",
            in_counter.write, in_counter.read, in_counter.write + in_counter.read);
    fprintf(file, "%*s |  %7d  |  %7d  |  %7d  |\n", 10, "Main",
            mem_counter.write, mem_counter.read, mem_counter.write + mem_counter.read);

    /*
     *  contagem absoluta de acertos exibida ao lado das taxas (requisito obrigatório) quase entreguei sem arrumar
     * Linha "Hits" mostra os valores absolutos; linha "Hit rate" mostra os percentuais.
     */
    fprintf(file, "%*s |  %7d  |  %7d  |  %7d  |\n", 10, "Hits",
            hit_counter.write, hit_counter.read, total_hits);
    fprintf(file, "%*s |  %.4f%% |  %.4f%% |  %.4f%% |\n\n", 10, "Hit rate",
            w_hitrate * 100, r_hitrate * 100, total_hitrate * 100);

    avg_cachetime = total_hitrate * hit_time + (1.0f - total_hitrate) * (hit_time + wr_time);
    fprintf(file, "Tempo médio de cache: %.4f ns\n\n", avg_cachetime);

    fclose(file);
    deallocateCache(cache, sets);
    return 0;
}
