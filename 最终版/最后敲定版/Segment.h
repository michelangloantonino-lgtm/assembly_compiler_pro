#ifndef SEGMENT_H
#define SEGMENT_H

#include "Hash.h"
#define TABLE_SIZE 1024

typedef struct segment {
	int start; // Position de debut (adresse) du segment dans la mémoire
	int size; // Taille du segment en unités de mémoire
	struct segment *next; //Pointeur vers le segment suivant dans la liste chainée
} Segment;

typedef struct memoryHandler {
	void **memory; //Tableau de pointeurs vers la mémoire allouée
	int total_size; //Taille totale de la mémoire gérée
	Segment *free_list; //Liste chainée des segments de mémoire libres
	HashMap *allocated; //Table de hachage (nom,segment)
} MemoryHandler;

MemoryHandler *memory_init(int size);
Segment *find_free_segment(MemoryHandler *handler, int start, int size, Segment **prev);
int create_segment(MemoryHandler *handler, const char *name, int start, int size);
int remove_segment(MemoryHandler *handler, const char *name);

#endif