#include "ds.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <regex.h>
// compile le motif + vérifie sa correspondance avec une chaine 
int matches(const char *pattern, const char *string){
    regex_t regex;
    int result = regcomp(&regex, pattern, REG_EXTENDED);
    if (result) {
        fprintf(stderr, "Regex compilation failed for pattern: %s\n", pattern);
        return 0;
    }
    result = regexec(&regex, string, 0, NULL, 0);
    regfree(&regex);
    return result == 0;
}
//5.2
//traite l'addressage immediat 
void *immediate_addressing(CPU *cpu, const char *operand){

    if (CPU == NULL){
        printf("Pas de CPU\n");
        return NULL;
    }
    if (operand == NULL){
        printf("Pas de operand\n");
        return NULL;
    }

    const char *pattern = "^[0-9]+$"; //on veut uniquement des chiffres (^ debut, + au moins 1, $ fin pour la regex)

    if (matches(pattern, operand)==NULL){//on verifie que c'est bien de l'adressage immédiat
        printf("Pas de l adressage immédiat\n")
        return NULL;
    }

    void *existe = hashmap_get(cpu->constant_pool, operand);
    if (existe) {//on verifie si la constante existe deja 
        printf("La constante existe deja\n");
        return existe;
    }

    //ca n'existe pas donc on l'alloue et l'inserre dans le pool
    int *res = malloc(sizeof(int));
    if (res==NULL){
        printf("res mal alloué dans immediate adressing\n");
        return NULL;
    }

    *res = atoi(operand);
    hashmap_insert(cpu->constant_pool, strdup(operand), res);
    return res;
}

//5.3
//traite l'adressage par registre
void *register_adressing(CPU *cpu, const char* operand){
    if (CPU == NULL){
        printf("Pas de CPU\n");
        return NULL;
    }
    if (operand == NULL){
        printf("Pas de operand\n");
        return NULL;
    }
    const char *pattern = "^(AX||BX||CX||DX)$"; //on veut uniquement des AX BX CX DX

    if (matches(pattern, operand)==NULL){//on verifie que c'est bien de l'adressage par registre
        printf("Pas de l adressage par registre\n")
        return NULL;
    }
    void *existe = hashmap_get(cpu->constant_pool, operand);
    if (existe) {//on verifie si la constante existe deja 
        printf("La registre existe deja\n");
        return existe;
    }
    printf("le registre n'existe pas\n");
    return NULL;
}

//5.4
//traite l'adressage direct 
void *memory_direct_addressing(CPU *cpu, const char* operand){
    if (CPU == NULL){
        printf("Pas de CPU\n");
        return NULL;
    }
    if (operand == NULL){
        printf("Pas de operand\n");
        return NULL;
    }
    const char *pattern = "^\\[[0-9]]+\\$"; //on verifie chaque ligne, avec l'adresse etant un chiffre

    if (matches(pattern, operand)==NULL){//on verifie que c'est bien de l'adressage par registre
        printf("Pas de l adressage par registre\n")
        return NULL;
    }
    int index;
    index= atoi(operand+1); // que des char dans operand donc on le passe en int 
    return load(cpu->memory_handler, "DS", index);
}

//5.5
//traite l'adressage indirect
void *register_indirect_addressing(CPU *cpu, const char*operand){
    if (CPU == NULL){
        printf("Pas de CPU\n");
        return NULL;
    }
    if (operand == NULL){
        printf("Pas de operand\n");
        return NULL;
    }
    const char *pattern = "^[A-Z][A-Z]$"; //nom constitué de 2 lettres majuscules
    if (matches(pattern, operand)==NULL){//on verifie que c'est bien de l'adressage indirect par registre
        printf("Pas de l adressage par registre\n")
        return NULL;
    }
    char* name = strcpy(operand);
    void *adress = hashmap_get(cpu->context, name);
    //passer adress en int
    return load(cpu->memory_handler, name, adress);
}

// 5.6

void handle_MOV(CPU* cpu, void* src, void* dest) {
    *(int*)dest = *(int*)src;
}

// 5.7 & 5.8 & 8.2

void* resolve_addressing(CPU* cpu, const char* operand) {
    void* ptr = NULL;
    // 1. Adressage avec override de segment explicite [SEG:REG]
    ptr = segment_override_addressing(cpu, operand);
    if (ptr) return ptr;
    // 2. Adressage immédiat
    ptr = immediate_addressing(cpu, operand);
    if (ptr) return ptr;
    // 3. Adressage par registre
    ptr = register_addressing(cpu, operand);
    if (ptr) return ptr;
    // 4. Adressage mémoire direct [i]
    ptr = memory_direct_addressing(cpu, operand);
    if (ptr) return ptr;
    // 5. Adressage indirect par registre [REG]
    ptr = register_indirect_addressing(cpu, operand);
    if (ptr) return ptr;
    // Aucun mode applicable
    return NULL;
}


CPU* setup_test_environment () {
    // Initialiser le CPU
    CPU * cpu = cpu_init (1024) ;
    if (!cpu ) {
        printf ("Error : CPU initializationfailed\n");
        return NULL ;
    }
    // Initialiser les registres avec des valeurs specifiques
    int * ax = (int *) hashmap_get ( cpu->context , "AX") ;
    int * bx = (int *) hashmap_get ( cpu->context , "BX") ;
    int * cx = (int *) hashmap_get ( cpu->context , "CX") ;
    int * dx = (int *) hashmap_get ( cpu->context , "DX") ;

    *ax = 3;
    *bx = 6;
    *cx = 100;
    *dx = 0;
    // Creer et initialiser le segment de donnees
    if (! hashmap_get ( cpu->memory_handler->allocated , "DS")){
        create_segment ( cpu->memory_handler , "DS", 0 , 20);
        // Initialiser le segment de donnes avec des valeurs de test
        for(int i = 0; i < 10; i ++) {
            int * value = (int *) malloc ( sizeof (int) ) ;
            *value = i * 10 + 5; // Valeurs 5, 15, 25, 35...
            store ( cpu->memory_handler , "DS", i , value ) ;
        }
    }
    printf("Test environment initialized.\n");
    return cpu ;
}
