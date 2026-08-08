#include <stdio.h>
#include <stdlib.h>
#include "compiler.h"

int main() {
    printf("========================================\n");
    printf("   COMPILATEUR - Mini Projet TC\n");
    printf("========================================\n\n");
    
    fs = fopen("codeSource.txt", "r");
    if(fs == NULL) { 
        printf("ERREUR : impossible d'ouvrir 'codeSource.txt'\n"); 
        return 1; 
    }
    
    fd = fopen("codeInterm.txt", "w");
    if(fd == NULL) { 
        printf("ERREUR : impossible de créer 'codeInterm.txt'\n"); 
        fclose(fs); 
        return 1; 
    }

    printf("Fichier source : codeSource.txt\n");
    printf("Compilation en cours...\n\n");
    
    // Initialiser le symbole
    sym = analyLex();
    
    // Vérifier le premier token
    printf("Premier token : %d\n", sym);
    
    P();
    emettre("Halte");
    
    fclose(fs);
    fclose(fd);

    printf("\n========================================\n");
    printf("   TABLE DES IDENTIFICATEURS\n");
    printf("========================================\n");
    printf("Pos | Nom           | Type       | Adresse\n");
    printf("----+---------------+------------+---------\n");
    
    for(int i = 0; i < nb_iden; i++) {
        char *type_str;
        if(tab_iden[i].type == INTEGER) 
            type_str = "integer";
        else if(tab_iden[i].type == CHAR) 
            type_str = "char";
        else if(tab_iden[i].type == -1)
            type_str = "non défini";
        else if(tab_iden[i].type == NB)
            type_str = "number";
        else
            type_str = "inconnu";
            
        printf("%3d | %-13s | %-10s | @%d\n", 
               i, tab_iden[i].nom, type_str, tab_iden[i].adresse);
    }
    
    printf("\n========================================\n");
    printf("Compilation terminée avec succès !\n");
    printf("Code intermédiaire : codeInterm.txt\n");
    printf("========================================\n\n");
    
    printf("CODE INTERMEDIAIRE GENERE :\n");
    printf("========================================\n");
    
    FILE *fc = fopen("codeInterm.txt", "r");
    if(fc) {
        char ligne[200];
        int num_ligne = 1;
        while(fgets(ligne, sizeof(ligne), fc)) {
            printf("%3d | %s", num_ligne++, ligne);
        }
        fclose(fc);
    }
    else {
        printf("Impossible de lire le fichier codeInterm.txt\n");
    }
    
    printf("========================================\n");
    return 0;
}
