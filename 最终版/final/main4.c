#include <stdio.h>
#include <stdlib.h>
#include "ds.h"

int main(){
    printf("debut des tests\n");
    printf("init cpu\n");
    CPU *cpu = cpu_init(1024);
    if (cpu==NULL) {
        printf("CPU Null\n");
        return 1;
    }

    printf("creation segment de taille 10\n");
    create_segment(cpu->memory_handler, "DS", 0, 10);

    printf("stockage de v1\n");
    int *v1 = malloc(sizeof(int));
    *v1 = 42;
    store(cpu->memory_handler, "DS", 0, v1);

    printf("stockage de v2\n");
    int *v2 = malloc(sizeof(int));
    *v2 = 99;
    store(cpu->memory_handler, "DS", 1, v2);

    printf("lecture\n");
    int *read1 = load(cpu->memory_handler, "DS", 0);
    printf("Valeur à DS[0] = %d\n", *read1);

    int *read2 = load(cpu->memory_handler, "DS", 1);
    printf("Valeur à DS[1] = %d\n", *read2);

    printf("destroy");
    cpu_destroy(cpu);

    return 0;
}
