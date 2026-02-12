#include "Segment.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 2.1 
// Initialiser la mémoire
MemoryHandler *memory_init(int size){
    MemoryHandler *gest = (MemoryHandler *)malloc(sizeof(MemoryHandler));
    if (gest==NULL){
        printf("Gestionnaire mal alloué\n");
        return NULL;
    }

    gest->memory = (void **)malloc(sizeof(void*) * size);
    if (gest->memory==NULL){
        printf("Tableau pointeurs vers la mémoire mal alloué\n");
        free(gest);
        return NULL;
    }
    for(int i; i<size;i++){
        gest->memory[i] = NULL;
    }

    gest->free_list = (Segment *)malloc(sizeof(Segment));
    if (gest->free_list==NULL){
        printf("Liste chaînée des segments de mémoire libre mal allouée\n");
        free(gest->memory);
        free(gest);
        return NULL;
    }

    gest->free_list->start = 0;
    gest->free_list->size = size;
    gest->free_list->next = NULL;

    gest->allocated = hashmap_create();
    if (gest->allocated==NULL){
        printf("Hashmap mal alloué\n");
        free(gest->free_list);
        free(gest->memory);
        free(gest);
        return NULL;
    }

    gest->total_size = size;
    return gest;
}

// 2.2 
// Retourner un segment libre existant ou NULL sinon
Segment *find_free_segment(MemoryHandler *handler, int start, int size, Segment **prev) {
    Segment *seg = handler->free_list;
    *prev = NULL;
    while (seg){
        if (seg->start <= start && (seg->start + seg->size) >= (start + size)) { //on verifie que l'emplacement est libre et quon a la place
            return seg;
        }
        *prev = seg;
        seg = seg->next;
    }
    return NULL;
}

// 2.3 
// Allouer un segment de mémoire de taille size a ladresse start
int create_segment(MemoryHandler *handler, const char *name, int start, int size) {
    Segment *prev = NULL;
    Segment *free_seg = find_free_segment(handler, start, size, &prev);
    if (free_seg==NULL){
        printf("Segment pas alloué car pas d'espace trouvé\n");
        return 0;
    }

    Segment *new_seg = (Segment *)malloc(sizeof(Segment));
    if (new_seg==NULL){
        printf("Segment pas alloué\n");
        return 0;
    }

    new_seg->start = start;
    new_seg->size = size;
    new_seg->next = NULL;
    hashmap_insert(handler->allocated, name, new_seg);

    if (free_seg->start == start){
        free_seg->start += size;
        free_seg->size -= size;
        if (free_seg->size == 0){
            if (prev)
                prev->next = free_seg->next;
            else
                handler->free_list = free_seg->next;
            free(free_seg);
        }
    } else {
        Segment *new_free = (Segment *)malloc(sizeof(Segment));
        if (new_free==NULL){
            printf("Segment libre non alloué\n");
            return 0;
        }
        new_free->start = start + size;
        new_free->size = (free_seg->start + free_seg->size) - (start + size);
        new_free->next = free_seg->next;

        free_seg->size = start - free_seg->start;
        free_seg->next = new_free;
    }

    return 1;
}

// 2.4 Libérer un segment
int remove_segment(MemoryHandler *handler, const char *name){
    Segment *current = hashmap_get(handler->allocated, name);
    if (current==NULL){
        printf("Erreur : Segment non trouvé\n");
        return 0;
    }

    hashmap_remove(handler->allocated, name);

    // Réintégrer dans la free_list
    Segment *free_seg = handler->free_list;
    Segment *free_prev = NULL;
    while (free_seg && free_seg->start < current->start){
        free_prev = free_seg;
        free_seg = free_seg->next;
    }

    current->next = free_seg;
    if (free_prev){
        free_prev->next = current;
    } else {
        handler->free_list = current;
    }

    if (current->next && current->start + current->size == current->next->start){ // Fusion avec segment suivant
        current->size += current->next->size;
        Segment *to_free = current->next;
        current->next = current->next->next;
        free(to_free);
    }

    if (free_prev && free_prev->start + free_prev->size == current->start){ // Fusion avec segment précédent
        free_prev->size += current->size;
        free_prev->next = current->next;
        free(current);
    }

    return 1;
}