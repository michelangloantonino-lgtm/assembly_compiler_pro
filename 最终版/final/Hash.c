#include "Hash.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TABLE_SIZE 128
#define TOMBSTONE ((void*) -1) //D'apres l'enoncé

//1.1
//fonction de hachage
unsigned long simple_hash(const char *key) {
    unsigned long hash = 0;
    while (*key) {
        hash = hash + *key;
        key++;
    }
    return hash;
}


//1.2
//création et initialisation d'une table de hachage avec ses sous structures
HashMap *hashmap_create(){
	HashMap *map = (HashMap *)malloc(sizeof(HashMap));
	if(!map){
		printf("La hashmap a mal été allouée");
		return NULL;
	}
	map->size = TABLE_SIZE;
	map->table = (HashEntry*)calloc(TABLE_SIZE, sizeof(HashEntry));
	if(!map->table){
		printf("Le tableau a mal été alloué");
		return NULL;
	}
	for(int i =0;i<TABLE_SIZE;i++){
		map->table[i].key = NULL;
		map->table[i].value = NULL;
	}
	return map;
}

//1.3
//inserer un element dans la table de hachage 
int hashmap_insert(HashMap *map, const char *key, void *value) {
	unsigned long cle = simple_hash(key) % TABLE_SIZE;//le modulo juste pr etre sur quon sort pas de la limite 
	for (int j = 0; j < TABLE_SIZE; j++) {
		unsigned long index = (cle + j) % TABLE_SIZE;
		if (map->table[index].key == NULL || map->table[index].key == (char*)-1) {
			map->table[index].key = strdup(key);
			map->table[index].value = value;
			return 1;
		}
	}
	printf("Table pleine, impossible d'insérer.\n");
	return 0;
}

//1.4
//trouver un element dans la table
void *hashmap_get(HashMap *map, const char *key) {
	unsigned long cle = simple_hash(key) % TABLE_SIZE;  // Limiter la valeur à TABLE_SIZE
	for (int j = 0; j < TABLE_SIZE; j++) {
		unsigned long index = (cle + j) % TABLE_SIZE;
		if (map->table[index].key == NULL) {
			return NULL;
		}
		if (map->table[index].key == TOMBSTONE) {
			continue;
		}
		if (strcmp(map->table[index].key, key) == 0) {
			return map->table[index].value;
		}
	}
	return NULL;
}

//1.5
//retirer un element de la table
int hashmap_remove(HashMap *map, const char *key){
	int cle = simple_hash(key);
	for (int j=0; j<TABLE_SIZE; j++){
		if (strcmp(map->table[(cle+j)%TABLE_SIZE].key,key)==0){//on verifie que la key est la meme que demandée puis que celle d'apres est soit nulle soit tombstone donc supprimée ou differente
			if (map->table[(cle+j+1)%TABLE_SIZE].key==NULL || map->table[(cle+j+1)%TABLE_SIZE].key==TOMBSTONE || strcmp(map->table[(cle+j+1)%TABLE_SIZE].key,key)==1){
				map->table[(cle+j)%TABLE_SIZE].key = TOMBSTONE;
				printf("Élement bien supprimé\n");
				return 1;
			}
		}
	}
	printf("Élement non trouvé donc pas supprimé\n");
	return 0;
}


//change the value of the key who is already in the tableau
int hashmap_change(HashMap *map,const char *key,void *val){
    if(hashmap_remove(map,key) == -1){
        return 0;
    }
    hashmap_insert(map,key,val);
    return 1;
}


//1.6
// on free les elements de la map puis la map
void hashmap_destroy(HashMap *map) {
	for (int i = 0; i < TABLE_SIZE; i++) {
		if (map->table[i].key != NULL && map->table[i].key != TOMBSTONE) {
			free(map->table[i].key);
			free(map->table[i].value);
		}
	}
    free(map->table);
    free(map);
}
