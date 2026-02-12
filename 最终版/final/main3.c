#include <stdio.h>
#include <stdlib.h>
#include "parser.h"

int main() {
    printf("debut des tests\n");

    printf("parse sur test.asm\n");
    ParserResult *result = parse("test.asm");

    if (result == NULL) {
        printf("Probleme au parsing du fichier\n");
        return 1;
    }

    printf("nombre d'instructions .DATA : %d\n", result->data_count);

    printf("nombre d'instructions .CODE : %d\n", result->code_count);

    printf("recuperation adresse mémoire pour var1\n");
    int *addr = (int *) hashmap_get(result->memory_locations, "var1");
    if (addr) {
        printf("adresse memoire de var1 : %d\n", *addr);
    } else {
        printf("variable var1 non trouvee dans la memoire\n");
    }
    print_parser_result(result);

    printf("liberation de la mémoire\n");
    free_parser_result(result);

    printf("fin du test parser\n");
    return 0;
}
