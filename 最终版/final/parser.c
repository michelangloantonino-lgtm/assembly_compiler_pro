#include "parser.h"
#include "Hash.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

//3.1
//La fonction permet d'analyser et de stocker une ligne de la section .data d'un programme en peusdo-assembleur.
Instruction *parse_data_instruction(const char *line, HashMap *memory_locations){
	Instruction *inst = (Instruction *)malloc(sizeof(Instruction)); //le resultat
	if (!inst){
		printf("Instruction inst mal allouée");
		return NULL;
	}
	
	char *token = strtok(strdup(line), " "); //Contient chaque information de line mot par mot
	if (!token){
		printf("token mal definit");
		return NULL;
	}
	
	inst->mnemonic = strdup(token); //1er mot : type
	
	token = strtok(NULL, " "); //va vers le 2e mot
	if (!token) {
		free(inst);
        	return NULL;
	}
	
	inst->operand1 = strdup(token); //2e mot : type
	
	token = strtok(NULL, " ");
	if (token){
		inst->operand2 = strdup(token); //3e mot (sil existe) valeur pour initialisation
	} else {
		inst->operand2 = NULL;
        }
        
	char *key = strdup(inst->mnemonic); //Pour le stockage
	int *address = (int *)malloc(sizeof(int));
	*address = memory_locations->size; //L'adresse est la taille actuelle
	hashmap_insert(memory_locations, key, address); //on stocke l'adresse memoire
	return inst;
}

//3.2
// analyse et stocke une ligne de la section code
Instruction *parse_code_instruction(const char *line, HashMap *labels, int code_count){
	Instruction *inst = (Instruction *)malloc(sizeof(Instruction));
	if (!inst){
		printf("Instruction inst mal allouée");
		return NULL;
	}
	
	char *token = strtok(strdup(line), " ");
	if (!token) {
		free(inst);
		return NULL;
	}
	
	if (strchr(token, ':')) { //Pour regarder si il y a un ':' donc une etiquette
		token[strlen(token) - 1] = '\0';  // Supprimer le ':', le token na plus que les instructions apres le :
		hashmap_insert(labels, token, &code_count); // etiquette x numero de ligne
		token = strtok(NULL, " ");//Mot dapres
	}
	
	//on sort chaque mot de la line et l'assigne a la bonne variable si necessaire comme 3.1
	inst->mnemonic = strdup(token);
	token = strtok(NULL, ", ");
	
	if (token){
		inst->operand1 = strdup(token);
	} else {
		inst->operand1 = NULL;
	}
	
	token = strtok(NULL, ", ");
	if (token){
		inst->operand2 = strdup(token);
	} else {
		inst->operand2 = NULL;
	}
	return inst;
}

//3.3
//Lit un fichier assembleur complete et identifie les sections data et code puis les traite de la manière appropriée avec des appels et retourne le tout en ParserResult
ParserResult *parse(const char *filename){
	FILE *file = fopen(filename, "r");//On ouvre le fichier avce les instructions
	if (file==NULL) {
		printf("Fichier %s mal ouvert",filename);
		return NULL;
	}
	
	ParserResult *result = (ParserResult *)malloc(sizeof(ParserResult));
	if (result==NULL){
		printf("Resultat mal alloué");
		return NULL;
	}
	
	result->data_instructions = NULL;
	result->code_instructions = NULL;
	result->labels = hashmap_create();
	result->memory_locations = hashmap_create();
	result->data_count = 0;
	result->code_count = 0;
	
	char line[1024]; //pas de tableau dynamique car ca crée des segmentation fault avec le fgets
	int type = 0; //data (0->1) ou code (0->2) sinon ca reste 0 pour dire qu'il ny a aucun des 2
	
	while (fgets(line, sizeof(line), file)) {
		char *line2 = strtok(line, "\n\r");//ligne sans les retour a la ligne
		if (!line2 || strlen(line2) == 0) { // Cas 1 : rien dans la ligne ou pas de ligne
			continue;
		}
		
		if (strcmp(line2, ".DATA") == 0) { //Cas 2 : data
			type = 1;
			continue;
		} else {
			if (strcmp(line2, ".CODE") == 0) { //Cas 3: code
				type = 2;
				continue;
			}
			if (type == 1) {  // Section .DATA
				Instruction *inst = parse_data_instruction(line2, result->memory_locations); //appel a la fonction de data
				if (inst) {
					result->data_instructions = realloc(result->data_instructions, (result->data_count + 1) * sizeof(Instruction *));
					result->data_instructions[result->data_count++] = inst; //insertion dans la structure
				}
			} else {
				if (type == 2) {  // Section .CODE
				Instruction *inst = parse_code_instruction(line2, result->labels, result->code_count); //appel a la fonction code
					if (inst) {
						result->code_instructions = realloc(result->code_instructions, 
						(result->code_count + 1) * sizeof(Instruction *));
						result->code_instructions[result->code_count++] = inst; //insertion dans la structure
					}
				}
			}
		}
	}
	fclose(file);
	return result;
}

//3.4 
//facultatif mais pour tester vaut mieux une fonction d'affichage on parcours chaque section et on affiche chaque element des structures avec differentiation des cas si on a une opérande 2 ou non
void print_parser_result(ParserResult *result){
	if (result==NULL){
		printf("resultat existe pas\n");
		return;
	}
	
	printf("Section .DATA :\n");
	for (int i = 0; i < result->data_count; i++) {
		printf("%s %s ", result->data_instructions[i]->mnemonic, result->data_instructions[i]->operand1);
		if (result->data_instructions[i]->operand2 != NULL) {
			printf("%s", result->data_instructions[i]->operand2);
		}
		printf("\n");
	}
	printf("\nSection .CODE :\n");
	for (int i = 0; i < result->code_count; i++) {
		printf("%s ", result->code_instructions[i]->mnemonic);
		if (result->code_instructions[i]->operand1 != NULL) {
			printf("%s ", result->code_instructions[i]->operand1);
		}
		if (result->code_instructions[i]->operand2 != NULL) {
			printf("%s", result->code_instructions[i]->operand2);
		}
		printf("\n");
	}
}

//3.5
void free_instruction(Instruction *instr) {
    if (!instr) return;
    if (instr->mnemonic) free(instr->mnemonic);
    if (instr->operand1) free(instr->operand1);
    if (instr->operand2) free(instr->operand2);
    free(instr);
}

void free_parser_result(ParserResult *result) {
    if (!result) return;

    for (int i = 0; i < result->data_count; i++) {
        free_instruction(result->data_instructions[i]);
    }
    free(result->data_instructions);

    for (int i = 0; i < result->code_count; i++) {
        free_instruction(result->code_instructions[i]);
    }
    free(result->code_instructions);

    hashmap_destroy(result->labels);
    hashmap_destroy(result->memory_locations);
    free(result);
}

