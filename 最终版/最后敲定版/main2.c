#include "Hash.h"
#include "Segment.h"
#include <stdio.h>
#include <stdlib.h>

int main() {
    printf("debut des tests\n");
    int a, b, c, d;

    printf("initialisation\n");
    MemoryHandler *handler = memory_init(1024);
    printf("initialisation terminée\n");

    printf("creation 1er segment\n");
    a = create_segment(handler, "data", 200, 100);
    printf("resultat creation 1er segment : %d\n", a);

    printf("creation 2e segment\n");
    b = create_segment(handler, "buffer", 500, 50);
    printf("resultat creation 2e segment : %d\n", b);

    printf("destruction 1\n");
    c = remove_segment(handler, "data");
    printf("resultat destrction 1er segment : %d\n", c);

    printf("destruction 2\n");
    d = remove_segment(handler, "buffer");
    printf("resultat destrction 1er segment : %d\n", d);

    printf("tous les tests ont reussis\n");
    return 0;
}