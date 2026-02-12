#include "parser.h"
#include "Hash.h"
#include "Segment.h"
#include "ds.h"
#include <stdlib.h>
#include <stdio.h>
#include "adress.h"
#include <string.h>
#include <ctype.h>
#include <limits.h>



char * trim (char *str){
    while (*str == '-' || *str == '\t' || *str == '\n' || *str == '\r') str++;
    
    char * end = str + strlen(str) - 1;
    while (end > str && (*end == '-' || *end == '\t' || *end == '\n' || *end == '\r' )){
    *end = '\0';
    end--;
    }
    return str;
}
    
int search_and_replace (char **str,HashMap *values ) {
    if (! str || !* str || ! values ) return 0;
    int replaced = 0;
    char * input = * str ;
    // Iterate through all keys in the hashmap
    for (int i = 0; i < values->size ; i ++) {
        if ( values->table[i].key && values->table[i].key != (void*) -1) {
            char *key = values->table[i].key;
            int value = (int)(long) values->table[i].value ;
            // Find potential substring match
            char* substr = strstr ( input , key ) ;
            if ( substr ) {
                // Construct replacement buffer
                char replacement [64];
                snprintf ( replacement , sizeof ( replacement ) , "%d", value ) ;
                // Calculate lengths
                int key_len = strlen ( key ) ;
                int repl_len = strlen ( replacement ) ;
                int remain_len = strlen ( substr + key_len ) ;
                 // Create new string
                char * new_str = ( char *) malloc ( strlen ( input ) - key_len + repl_len + 1);
                strncpy ( new_str , input , substr - input ) ;
                new_str [ substr - input ] = '\0';
                strcat ( new_str , replacement ) ;
                strcat ( new_str , substr + key_len ) ;
                // Free and update original string
                free ( input ) ;
                *str = new_str ;
                input = new_str ;
    
                replaced = 1;
            }
        }
    }
    // Trim the final string
    if ( replaced ) {
        char * trimmed = trim ( input ) ;
        if ( trimmed != input ) {
            memmove ( input , trimmed , strlen ( trimmed ) + 1) ;
        }
    }
    return replaced ;
}
// ex 6.1
int resolve_constants(ParserResult *result) {
    int replaced = 0;
    for (int i = 0; i < result->code_count; i++) {
        Instruction *instr = result->code_instructions[i];
        // Remplacer les références aux variables de données
        if (instr->operand1) {
            replaced |= search_and_replace(&instr->operand1, result->memory_locations);
        }
        if (instr->operand2) {
            replaced |= search_and_replace(&instr->operand2, result->memory_locations);
        }
        // Remplacer les références aux étiquettes
        if (instr->operand1) {
            replaced |= search_and_replace(&instr->operand1, result->labels);
        }
        if (instr->operand2) {
            replaced |= search_and_replace(&instr->operand2, result->labels);
        }
    }
    return replaced;
}

// ex 6.3

void allocate_code_segment(CPU *cpu, Instruction **code_instructions, int code_count) {
    // 1. Réinitialisation du pointeur d'instruction
    int *ip = (int *)hashmap_get(cpu->context, "IP");
    if (ip) {
        *ip = 0;
    }

    // 2. Recherche d'un bloc libre adapté
    Segment *s = cpu->memory_handler->free_list;
    while (s) {
        if (s->size >= code_count) {
            // 3. Allocation du segment CS
            if (create_segment(cpu->memory_handler, "CS", s->start, code_count) != 0) {
                fprintf(stderr, "allocate_code_segment : échec de l'allocation du segment CS\n");
                return;
            }
            // 4. Récupération du segment CS alloué
            Segment *cs = (Segment *)hashmap_get(cpu->memory_handler->allocated, "CS");
            if (!cs) {
                fprintf(stderr, "allocate_code_segment : segment CS introuvable après allocation\n");
                return;
            }
            // 5. Copie des instructions dans la mémoire du segment CS
            for (int i = 0; i < code_count; ++i) {
                cpu->memory_handler->memory[cs->start + i] = code_instructions[i];
            }
            return;
        }
        s = s->next;
    }

    // 6. Aucun bloc libre suffisant trouvé
    fprintf(stderr, "allocate_code_segment : aucun bloc libre suffisant\n");
}

// ex 6.4 & 7.3 & 8.7
int handle_instruction(CPU *cpu, Instruction *instr, void *src, void *dest) {
    if (!cpu || !instr) return -1;

    // MOV dst, src
    if (strcmp(instr->mnemonic, "MOV") == 0) {
        handle_MOV(cpu, src, dest);
        return 0;
    }
    // ADD dst, src
    else if (strcmp(instr->mnemonic, "ADD") == 0) {
        *(int*)dest += *(int*)src;
        return 0;
    }
    // CMP dst, src
    else if (strcmp(instr->mnemonic, "CMP") == 0) {
        int *zf = (int*)hashmap_get(cpu->context, "ZF");
        int *sf = (int*)hashmap_get(cpu->context, "SF");
        if (zf) *zf = (*(int*)dest == *(int*)src);
        if (sf) *sf = (*(int*)dest < *(int*)src);
        return 0;
    }
    // JMP address
    else if (strcmp(instr->mnemonic, "JMP") == 0) {
        hashmap_change(cpu->context, "IP", atoi(instr->operand1));
        return 0;
    }
    // JZ address
    else if (strcmp(instr->mnemonic, "JZ") == 0) {
        if (hashmap_get(cpu->context, "ZF") == 1) {
            hashmap_change(cpu->context, "IP", atoi(instr->operand1));
        }
        return 0;
    }
    // JNZ address
    else if (strcmp(instr->mnemonic, "JNZ") == 0) {
        if (hashmap_get(cpu->context, "ZF") == 0) {
            hashmap_change(cpu->context, "IP", atoi(instr->operand1));
        }
        return 0;
    }
    // HALT
    else if (strcmp(instr->mnemonic, "HALT") == 0) {
        Segment *free_seg = cpu->memory_handler->free_list;
        hashmap_change(cpu->context, "IP", free_seg->start + free_seg->size);
        return 0;
    }
    // PUSH reg ou PUSH
    else if (strcmp(instr->mnemonic, "PUSH") == 0) {
        const char *reg = instr->operand1 ? instr->operand1 : "AX";
        int val = hashmap_get(cpu->context, reg);
        if (push_value(cpu, val) != 0) {
            fprintf(stderr, "handle_instruction: PUSH overflow\n");
            return -1;
        }
        return 0;
    }
    // POP reg ou POP
    else if (strcmp(instr->mnemonic, "POP") == 0) {
        const char *reg = instr->operand1 ? instr->operand1 : "AX";
        int popped;
        if (pop_value(cpu, &popped) != 0) {
            fprintf(stderr, "handle_instruction: POP underflow\n");
            return -1;
        }
        hashmap_change(cpu->context, reg, popped);
        return 0;
    }
    // ALLOC : allocation dynamique du segment ES
    else if (strcmp(instr->mnemonic, "ALLOC") == 0) {
        return alloc_es_segment(cpu);
    }
    // FREE : libération du segment ES
    else if (strcmp(instr->mnemonic, "FREE") == 0) {
        return free_es_segment(cpu);
    }

    fprintf(stderr, "handle_instruction: mnémonique inconnu '%s'\n", instr->mnemonic);
    return -1;
}

// ex 6.5


int execute_instruction(CPU *cpu, Instruction *instr) {
    if (!cpu || !instr) {
        fprintf(stderr, "execute_instruction : paramètres invalides\n");
        return -1;
    }

    // Résolution des opérandes
    void *dest = NULL;
    void *src  = NULL;
    if (instr->operand1) {
        dest = resolve_addressing(cpu, instr->operand1);
        if (!dest && instr->operand2) {
            fprintf(stderr, "execute_instruction : échec résolution dest '%s'\n", instr->operand1);
            return -1;
        }
    }
    if (instr->operand2) {
        src = resolve_addressing(cpu, instr->operand2);
        if (!src) {
            fprintf(stderr, "execute_instruction : échec résolution src '%s'\n", instr->operand2);
            return -1;
        }
    }

    // Délégation à handle_instruction
    return handle_instruction(cpu, instr, src, dest);
}

// ex 6.6

Instruction* fetch_next_instruction(CPU *cpu) {
    if (!cpu) {
        fprintf(stderr, "fetch_next_instruction : CPU invalide\n");
        return NULL;
    }
    // Récupérer le segment de code CS
    Segment *cs = (Segment *)hashmap_get(cpu->memory_handler->allocated, "CS");
    if (!cs) {
        fprintf(stderr, "fetch_next_instruction : segment CS introuvable\n");
        return NULL;
    }
    // Récupérer le registre IP
    int *ip = (int *)hashmap_get(cpu->context, "IP");
    if (!ip) {
        fprintf(stderr, "fetch_next_instruction : registre IP introuvable\n");
        return NULL;
    }
    int idx = *ip;
    // Vérifier les limites
    if (idx < 0 || idx >= cs->size) {
        fprintf(stderr, "fetch_next_instruction : IP hors limites (%d)\n", idx);
        return NULL;
    }
    // Charger l'instruction depuis la mémoire
    Instruction *instr = (Instruction *)cpu->memory_handler->memory[cs->start + idx];
    // Incrémenter IP
    (*ip)++;
    return instr;
}

// ex 6.7


void print_data_segment(CPU *cpu) {
    if (!cpu || !cpu->memory_handler) {
        fprintf(stderr, "print_data_segment : CPU ou gestionnaire de mémoire invalide\n");
        return;
    }
    MemoryHandler *mh = cpu->memory_handler;
    // Récupérer le segment DS
    Segment *ds = (Segment *)hashmap_get(mh->allocated, "DS");
    if (!ds) {
        fprintf(stderr, "print_data_segment : segment DS introuvable\n");
        return;
    }
    // Affichage du contenu du segment
    printf("Contenu du segment de données [DS]: [");
    for (int i = 0; i < ds->size; ++i) {
        void *elem = mh->memory[ds->start + i];
        if (elem) {
            int *val = (int *)elem;
            printf("%d", *val);
        } else {
            printf("NULL");
        }
        if (i < ds->size - 1) printf(", ");
    }
    printf("]\n");
}


static void print_cpu_state(CPU *cpu) {
    if (!cpu) return;
    printf("\n=== État du CPU ===\n");
    // Affichage des registres AX, BX, CX, DX, IP, ZF, SF
    const char *regs[] = {"AX","BX","CX","DX","IP","ZF","SF"};
    for (int i = 0; i < 7; ++i) {
        int *val = (int *)hashmap_get(cpu->context, regs[i]);
        printf("%s = %d  ", regs[i], val ? *val : 0);
    }
    printf("\n");
    // Affichage du segment de données
    print_data_segment(cpu);
    printf("===================\n");
}

int run_program(CPU *cpu) {
    if (!cpu) {
        fprintf(stderr, "run_program : CPU invalide\n");
        return -1;
    }
    // État initial
    printf("*** État initial du CPU ***\n");
    print_cpu_state(cpu);

    while (1) {
        printf("Appuyez sur Entrée pour prochaine instruction, 'q' puis Entrée pour quitter...\n");
        int c = getchar();
        if (c == 'q') {
            printf("Exécution interrompue par l'utilisateur.\n");
            break;
        }
        // Récupération de l'instruction
        Instruction *instr = fetch_next_instruction(cpu);
        if (!instr) {
            printf("Plus d'instruction ou erreur de fetch, arrêt de l'exécution.\n");
            break;
        }
        // Affichage de l'instruction
        printf("--> %s %s%s%s\n",
               instr->mnemonic,
               instr->operand1 ? instr->operand1 : "",
               instr->operand2 ? ", " : "",
               instr->operand2 ? instr->operand2 : "");
        // Exécution de l'instruction
        execute_instruction(cpu, instr);
        // Affichage de l'état après exécution
        print_cpu_state(cpu);
    }

    // État final
    printf("*** État final du CPU ***\n");
    print_cpu_state(cpu);
    return 0;
}

// 7.2


int push_value(CPU *cpu, int value) {
    if (!cpu) return -1;
    int *sp = (int *)hashmap_get(cpu->context, "SP");
    if (!sp) return -1;
    Segment *ss = (Segment *)hashmap_get(cpu->memory_handler->allocated, "SS");
    if (!ss) return -1;
    int new_sp = *sp - 1;
    if (new_sp < ss->start) {
        fprintf(stderr, "push_value: stack overflow\n");
        return -1;
    }
    int *p = malloc(sizeof(int));
    if (!p) return -1;
    *p = value;
    cpu->memory_handler->memory[new_sp] = p;
    *sp = new_sp;
    return 0;
}

int pop_value(CPU *cpu, int *dest) {
    if (!cpu || !dest) return -1;
    int *sp = (int *)hashmap_get(cpu->context, "SP");
    if (!sp) return -1;
    Segment *ss = (Segment *)hashmap_get(cpu->memory_handler->allocated, "SS");
    if (!ss) return -1;
    int top = ss->start + ss->size;
    if (*sp >= top) {
        fprintf(stderr, "pop_value: stack underflow\n");
        return -1;
    }
    void *ptr = cpu->memory_handler->memory[*sp];
    if (!ptr) return -1;
    int *p = (int *)ptr;
    *dest = *p;
    free(p);
    cpu->memory_handler->memory[*sp] = NULL;
    (*sp)++;
    return 0;
}

// 8.1

void* segment_override_addressing(CPU* cpu, const char* operand) {
    if (!cpu || !operand) return NULL;
    int len = strlen(operand);
    // Doit être au moins "[X: Y]" (6 caractères)
    if (len < 6 || operand[0] != '[' || operand[len-1] != ']') return NULL;
    // Extraire le contenu sans crochets
    char buf[16];
    if (len-2 >= (int)sizeof(buf)) return NULL;
    memcpy(buf, operand+1, len-2);
    buf[len-2] = '\0';
    // Séparer segment et registre
    char* sep = strchr(buf, ':');
    if (!sep) return NULL;
    *sep = '\0';
    const char* segName = buf;
    const char* regName = sep + 1;
    // Vérifier noms (2 lettres et majuscules)
    if (!(isupper(segName[0]) && isupper(segName[1]) && segName[2] == '\0')) return NULL;
    if (!(isupper(regName[0]) && isupper(regName[1]) && regName[2] == '\0')) return NULL;
    // Récupérer le segment du CPU
    Segment* seg = (Segment*)hashmap_get(cpu->memory_handler->allocated, segName);
    if (!seg) return NULL;
    // Récupérer la valeur du registre (offset)
    int* regVal = (int*)hashmap_get(cpu->context, regName);
    if (!regVal) return NULL;
    int offset = *regVal;
    // Vérifier les limites
    if (offset < 0 || offset >= seg->size) return NULL;
    // Retourner le pointeur vers la donnée
    return cpu->memory_handler->memory[seg->start + offset];
}

// 8.3

int find_free_address_strategy(MemoryHandler *handler, int size, int strategy) {
    if (!handler || size <= 0) return -1;
    Segment *s = handler->free_list;
    int best_address = -1;
    int best_diff;

    switch (strategy) {
        case 0: // First Fit
            while (s) {
                if (s->size >= size) {
                    return s->start;
                }
                s = s->next;
            }
            return -1;

        case 1: // Best Fit
            best_diff = INT_MAX;
            while (s) {
                if (s->size >= size) {
                    int diff = s->size - size;
                    if (diff < best_diff) {
                        best_diff = diff;
                        best_address = s->start;
                    }
                }
                s = s->next;
            }
            return best_address;

        case 2: // Worst Fit
            best_diff = -1;
            while (s) {
                if (s->size >= size) {
                    int diff = s->size - size;
                    if (diff > best_diff) {
                        best_diff = diff;
                        best_address = s->start;
                    }
                }
                s = s->next;
            }
            return best_address;

        default:
            fprintf(stderr, "find_free_address_strategy: stratégie inconnue %d\n", strategy);
            return -1;
    }
}

// 8.5

int alloc_es_segment(CPU *cpu) {
    if (!cpu) return -1;
    MemoryHandler *mh = cpu->memory_handler;
    if (!mh) return -1;

    // Récupération des paramètres
    int size = hashmap_get(cpu->context, "AX");
    int strategy = hashmap_get(cpu->context, "BX");
    int *zf = (int *)hashmap_get(cpu->context, "ZF");
    int *es = (int *)hashmap_get(cpu->context, "ES");
    if (!zf || !es) return -1;

    // Recherche du bloc libre selon la stratégie
    int addr = find_free_address_strategy(mh, size, strategy);
    if (addr < 0) {
        *zf = 1;
        *es = -1;
        return -1;
    }

    // Création du segment ES
    if (create_segment(mh, "ES", addr, size) != 0) {
        *zf = 1;
        *es = -1;
        return -1;
    }

    // Initialisation du segment ES avec des zéros
    for (int i = 0; i < size; ++i) {
        int *p = (int *)malloc(sizeof(int));
        if (!p) {
            *zf = 1;
            *es = -1;
            return -1;
        }
        *p = 0;
        mh->memory[addr + i] = p;
    }

    // Mise à jour des registres ES et ZF
    *es = addr;
    *zf = 0;
    return 0;
}

// 8.6

int free_es_segment(CPU *cpu) {
    if (!cpu) return -1;
    MemoryHandler *mh = cpu->memory_handler;
    if (!mh) return -1;

    // Récupérer le segment ES
    Segment *es_seg = (Segment *)hashmap_get(mh->allocated, "ES");
    if (!es_seg) {
        fprintf(stderr, "free_es_segment: segment ES introuvable\n");
        return -1;
    }

    // Libération individuelle de chaque cellule
    for (int i = 0; i < es_seg->size; ++i) {
        void *ptr = mh->memory[es_seg->start + i];
        if (ptr) {
            free(ptr);
            mh->memory[es_seg->start + i] = NULL;
        }
    }

    // Suppression du segment de la table des segments alloués
    if (remove_segment(mh, "ES") != 0) {
        fprintf(stderr, "free_es_segment: échec suppression du segment ES\n");
        return -1;
    }

    // Réinitialisation du registre ES
    int *es_reg = (int *)hashmap_get(cpu->context, "ES");
    if (es_reg) {
        *es_reg = -1;
    }

    return 0;
}


















