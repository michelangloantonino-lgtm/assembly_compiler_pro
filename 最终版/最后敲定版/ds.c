#include "ds.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//4.1
//initialise le processeur et les structures associées
CPU *cpu_init(int memory_size){
    CPU *processeur = (CPU *)malloc(sizeof(CPU));
    if (processeur == NULL){
        printf("Erreur d'allocation du processeur");
        return NULL;
    }

    processeur->memory_handler = memory_init(memory_size); //appel a une fonction de l'ex2
    if (processeur->memory_handler == NULL){
        printf("Erreur d'allocation du gestionaire de mémoire\n");
        free(processeur);
        return NULL;
    }
    
    processeur->context = (HashMap*)malloc(sizeof(HashMap));
    if (processeur->context == NULL){
        printf("Erreur d'allocation de la hashmap\n");
        free(processeur->memory_handler);
        free(processeur);
        return NULL;
    }
    processeur->context = hashmap_create();
    hashmap_insert(processeur->context,"AX",0); //on rentre les registres et leur valeurs
    hashmap_insert(processeur->context,"BX",0);
    hashmap_insert(processeur->context,"CX",0);
    hashmap_insert(processeur->context,"DX",0);

    processeur->constant_pool = (HashMap*)malloc(sizeof(HashMap));
    if (processeur->constant_pool == NULL){
        printf("Erreur d'allocation de la hashmap\n");
        free(processeur->memory_handler);
        free(processeur->context);
        free(processeur);
        return NULL;
    }
    processeur->constant_pool = hashmap_create();

    return processeur;
}

//4.2
//libere toutes les structures du processeur puis le processeur
void cpu_destroy(CPU *cpu){
    if (cpu==NULL){
        printf("cpu a detruire = NULL\n");
        return;
    }
    // les if pour eviter de désallouer une structure deja null
    if (cpu->memory_handler){
        hashmap_destroy(cpu->memory_handler->allocated);
        free(cpu->memory_handler->memory);
        free(cpu->memory_handler);
    }

    if (cpu->context){
        hashmap_destroy(cpu->context);
    }

    if (cpu->constant_pool){
        hashmap_destroy(cpu->constant_pool);
    }

    free(cpu);
}

//4.3
//stocke une donnée a une position donnée d'un segment donné
void store(MemoryHandler *handler, const char *segment_name, int pos, void *data){
    if (handler==NULL){
        printf("Pas de Handler dans la fontion store\n");
        return;
    }
    if (segment_name==NULL){
        printf("Pas de segment_name dans la fonction store\n");
        return;
    }
    if (data==NULL){
        printf("Pas de data dans la fonction store\n");
        return;
    }

    Segment *segment = (Segment*)hashmap_get(handler->allocated, segment_name); //on trouve le segment avec le nom donné 
    if (segment==NULL){
        printf("segment mal get dans store\n");
        return;
    }
    if(pos<0 || pos>=segment->size){ //et on vérifie si pos ne depasse pas la taille et reste valide
        printf("probleme position segment dans store\n");
        return;
    }
    handler->memory[segment->start + pos] = data; //on stocke les données a la position prevue
}

//4.4
//recupere une donnée stockée a une positon d'un segment donné
void *load(MemoryHandler *handler, const char *segment_name, int pos){
    if (handler==NULL){
        printf("Pas de Handler dans la fontion load\n");
        return NULL;
    }
    if (segment_name==NULL){
        printf("Pas de segment_name dans la fonction load\n");
        return NULL;
    }

    Segment *segment = (Segment *)hashmap_get(handler->allocated, segment_name); //cf question d'avant
    if (segment==NULL){
        printf("segment mal get dans load\n");
        return NULL;
    }

    if(pos<0 || pos>=segment->size){ 
        printf("probleme position segment dans load\n");
        return NULL;
    }

    void *data = handler->memory[segment->start + pos];

    return data;
}

//4.5
//alloue le segment de données en fonction du parser
void allocate_varibales(CPU *cpu, Instruction** data_instructions, int data_count){
    if (cpu==NULL){
        printf("cpu == NULL dans allocate variables");
        return;
    }
    if (data_instructions==NULL){
        printf("data_instructions == NULL dans allocate variables");
        return;
    }

    int total_size = 0;
    for (int i = 0; i < data_count; i++) {
        total_size = total_size + 1; //on part du principe que toutes les données sont des entiers comme precisé dans l'énoncé (on laisse la boucle si jamais on veut mettre autre chose que des entiers)
    }

    Segment *ds_segment = (Segment *)hashmap_get(cpu->memory_handler->allocated, "DS");
    if (ds_segment==NULL) {
        printf("segment DS mal enregistré dans la mémoire\n");
        return;
    }

    for (int i = 0; i < data_count; i++) {
        int *value = malloc(sizeof(int)); //toujours que des int
        *value = atoi(data_instructions[i]->operand2);  //data_instruction on a que des char* donc on doit les convertir en int
        store(cpu->memory_handler, "DS", i, value);
    }
}
