#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Hash.h"

int main() {
	printf("On commence\n");
	printf("Test create\n");
	HashMap *map = hashmap_create();
	HashEntry *mot1 = (HashEntry *)malloc(sizeof(HashEntry));
	HashEntry *mot2 = (HashEntry *)malloc(sizeof(HashEntry));
	HashEntry *mot3 = (HashEntry *)malloc(sizeof(HashEntry));
	if (!mot1 || !mot2 || !mot3) {
	    printf("Erreur d'allocation mémoire\n");
	    free(mot1); free(mot2); free(mot3);
	    return 1;
	}
	
	printf("Initialisation des mots\n");
	mot1->key = strdup("abc");
	mot1->value = strdup("abc");
	mot2->key = strdup("def");
	mot2->value = strdup("def");
	mot3->key = strdup("ghi");
	mot3->value = strdup("ghi");
	
	printf("Test insert\n");
	if (!hashmap_insert(map, mot1->key, mot1->value)) printf("Erreur insertion mot1\n");
	if (!hashmap_insert(map, mot2->key, mot2->value)) printf("Erreur insertion mot2\n");
	if (!hashmap_insert(map, mot3->key, mot3->value)) printf("Erreur insertion mot3\n");
	printf("Test get\n");
	void *val = hashmap_get(map, "ghi");
	if (val) {
	    printf("Valeur récupérée : %s\n", (char*)val);
	} else {
	    printf("Erreur: valeur introuvable !\n");
	}
	printf("Test remove\n");
	hashmap_remove(map, "ghi");
	printf("Test destroy\n");
	hashmap_destroy(map);

    printf("Ça compile et s'exécute\n");
    return 0;
}

