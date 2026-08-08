/* ============================================================================
   FICHIER: compiler.c - VERSION FINALE CORRIGÉE
   ============================================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "compiler.h"

FILE *fs;
FILE *fd;
Token symbole;
int sym;

char mot_cle[15][20] = {
    "program","var","integer","char","begin","end",
    "if","then","else","while","do",
    "read","readln","write","writeln"
};

int id_mot_cle[15] = {
    PROGRAM, VAR, INTEGER, CHAR, BEGIN, END,
    IF, THEN, ELSE, WHILE, DO,
    READ, READLN, WRITE, WRITELN
};

Identificateur tab_iden[200];
int nb_iden = 0;

char ch[100];
int z = 0;

int compteur_etiq = 0;
int type_courant;
int type_exp;

int creer_etiq() { 
    return ++compteur_etiq; 
}

void emettre(char* instruction) { 
    if(fd) {
        fprintf(fd, "%s\n", instruction);
        fflush(fd);
    }
}

int carSuivant() { 
    return fgetc(fs); 
}

void Reculer(int k) { 
    fseek(fs, -k, SEEK_CUR); 
}

int UniLexId() {
    for(int i=0; i<15; i++) 
        if(strcmp(mot_cle[i], ch)==0) 
            return id_mot_cle[i];
    return ID;
}

int RangerId() {
    for(int s=0; s<nb_iden; s++) 
        if(strcmp(tab_iden[s].nom, ch)==0) 
            return s;
    
    strcpy(tab_iden[nb_iden].nom, ch);
    tab_iden[nb_iden].type = -1;  // Type non défini au départ
    tab_iden[nb_iden].adresse = nb_iden;
    nb_iden++;
    return nb_iden-1;
}

int analyLex() {
    int etat = 0;
    int car;
    z = 0;
    
    while(1) {
        switch(etat) {
            case 0:
                car = carSuivant();
                if(car==EOF) { 
                    symbole.ul = FIN; 
                    symbole.att = 0; 
                    return FIN; 
                }
                if(car==' ' || car=='\t' || car=='\r' || car=='\n') { 
                    etat = 0; 
                    break; 
                }
                if(isalpha(car)) { 
                    ch[z++] = tolower(car); 
                    etat = 1; 
                    break; 
                }
                if(isdigit(car)) { 
                    ch[z++] = car; 
                    etat = 3; 
                    break; 
                }
                if(car=='(') {
                    int next = carSuivant();
                    if(next=='*') { 
                        etat = 50; 
                        break; 
                    }
                    else { 
                        Reculer(1); 
                        symbole.ul = PO; 
                        symbole.att = 0; 
                        return PO; 
                    }
                }
                if(car=='<') { etat=5; break; }
                if(car=='>') { etat=10; break; }
                if(car=='=') { 
                    symbole.ul = OPREL; 
                    symbole.att = 1; 
                    return OPREL; 
                }
                if(car==':') { etat=15; break; }
                if(car==';') { 
                    symbole.ul = PV; 
                    symbole.att = 0; 
                    return PV; 
                }
                if(car==',') { 
                    symbole.ul = VIRGULE; 
                    symbole.att = 0; 
                    return VIRGULE; 
                }
                if(car=='.') { 
                    symbole.ul = POINT; 
                    symbole.att = 0; 
                    return POINT; 
                }
                if(car==')') { 
                    symbole.ul = PF; 
                    symbole.att = 0; 
                    return PF; 
                }
                if(car=='+' || car=='-') { 
                    symbole.ul = OPADD; 
                    symbole.att = (car=='+') ? 1 : 2; 
                    return OPADD; 
                }
                if(car=='*' || car=='/' || car=='%') {
                    symbole.ul = OPMUL;
                    symbole.att = (car=='*') ? 1 : (car=='/') ? 2 : 3;
                    return OPMUL;
                }
                if(car=='|') {
                    int next = carSuivant();
                    if(next=='|') { 
                        symbole.ul = OPADD; 
                        symbole.att = 3; 
                        return OPADD; 
                    }
                    else { 
                        printf("Erreur lexicale : | isolé\n"); 
                        exit(1); 
                    }
                }
                if(car=='&') {
                    int next = carSuivant();
                    if(next=='&') { 
                        symbole.ul = OPMUL; 
                        symbole.att = 4; 
                        return OPMUL; 
                    }
                    else { 
                        printf("Erreur lexicale : & isolé\n"); 
                        exit(1); 
                    }
                }
                printf("Erreur lexicale : caractère inconnu '%c' (code: %d)\n", car, car);
                exit(1);
                
            case 1:
                car = carSuivant();
                if(isalpha(car) || isdigit(car)) { 
                    ch[z++] = tolower(car); 
                    etat = 1; 
                }
                else { 
                    ch[z] = '\0'; 
                    Reculer(1); 
                    etat = 2; 
                }
                break;
                
            case 2:
                symbole.ul = UniLexId();
                if(symbole.ul == ID) 
                    symbole.att = RangerId();
                else 
                    symbole.att = 0;
                return symbole.ul;
                
            case 3:
                car = carSuivant();
                if(isdigit(car)) { 
                    ch[z++] = car; 
                    etat = 3; 
                }
                else { 
                    ch[z] = '\0'; 
                    Reculer(1); 
                    etat = 4; 
                }
                break;
                
            case 4:
                symbole.ul = NB;
                symbole.att = atoi(ch);
                return NB;
                
            case 5:
                car = carSuivant();
                if(car=='=') { 
                    symbole.ul = OPREL; 
                    symbole.att = 4; 
                    return OPREL; 
                }
                else if(car=='>') { 
                    symbole.ul = OPREL; 
                    symbole.att = 2; 
                    return OPREL; 
                }
                else { 
                    Reculer(1); 
                    symbole.ul = OPREL; 
                    symbole.att = 3; 
                    return OPREL; 
                }
                
            case 10:
                car = carSuivant();
                if(car=='=') { 
                    symbole.ul = OPREL; 
                    symbole.att = 6; 
                    return OPREL; 
                }
                else { 
                    Reculer(1); 
                    symbole.ul = OPREL; 
                    symbole.att = 5; 
                    return OPREL; 
                }
                
            case 15:
                car = carSuivant();
                if(car=='=') { 
                    symbole.ul = OPAFF; 
                    symbole.att = 0; 
                    return OPAFF; 
                }
                else { 
                    Reculer(1); 
                    symbole.ul = DEUXPOINTS; 
                    symbole.att = 0; 
                    return DEUXPOINTS; 
                }
                
            case 50:
                car = carSuivant();
                if(car==EOF) { 
                    printf("Erreur lexicale : commentaire non fermé\n"); 
                    exit(1); 
                }
                if(car=='*') {
                    int next = carSuivant();
                    if(next==')') { 
                        etat = 0; 
                        break; 
                    }
                    else { 
                        Reculer(1); 
                        etat = 50; 
                        break; 
                    }
                } 
                else { 
                    etat = 50; 
                    break; 
                }
        }
    }
}

int symbole_suivant(void) { 
    return analyLex(); 
}

void erreur(char* message) { 
    printf("❌ ERREUR SYNTAXIQUE : %s\n", message);
    printf("   Symbole trouvé : %d\n", sym);
    exit(1); 
}

void accepter(int T) { 
    if(sym == T) {
        sym = symbole_suivant();
    }
    else { 
        char msg[200]; 
        sprintf(msg, "Attendu code %d, trouvé code %d", T, sym); 
        erreur(msg); 
    } 
}

int compatible(int type1, int type2) {
    if(type1 == type2) return 1;
    if(type1 == -1 || type2 == -1) return 0;  // Type non défini
    if((type1==INTEGER && type2==NB) || (type1==NB && type2==INTEGER)) return 1;
    return 0;
}

// Déclarations anticipées
void Dcl_prime(void);
void Liste_id(void);
void Liste_id_prime(void);
void Type(void);
void Inst_compose(void);
void Inst(void);
void Liste_inst(void);
void Liste_inst_prime(void);
void I(void);
void Exp(void);
void Exp_prime(void);
void Exp_simple(void);
void Exp_simple_prime(void);
void Terme(void);
void Terme_prime(void);
void Facteur(void);

void P(void) {
    if(sym == PROGRAM) {
        accepter(PROGRAM);
        if(sym != ID) erreur("Identificateur attendu après 'program'");
        accepter(ID);
        accepter(PV);
        Dcl_prime();
        Inst_compose();
        accepter(POINT);
        printf("✅ Programme syntaxiquement correct!\n");
    } 
    else {
        erreur("Le programme doit commencer par 'program'");
    }
}

/* ✅ CORRECTION : Déclaration de variables */
void Dcl_prime() {
    if(sym == VAR) {
        accepter(VAR);
        
        // Tableau pour stocker les indices des IDs collectés
        int ids_indices[50];
        int nb_ids = 0;
        
        // Collecter le premier identificateur
        if(sym != ID) erreur("Identificateur attendu après 'var'");
        ids_indices[nb_ids++] = symbole.att;
        accepter(ID);
        
        // Collecter les identificateurs supplémentaires séparés par virgules
        while(sym == VIRGULE) {
            accepter(VIRGULE);
            if(sym != ID) erreur("Identificateur attendu après ','");
            ids_indices[nb_ids++] = symbole.att;
            accepter(ID);
        }
        
        accepter(DEUXPOINTS);
        Type();
        accepter(PV);
        
        // Affecter le type courant à tous les identificateurs collectés
        for(int i = 0; i < nb_ids; i++) {
            int idx = ids_indices[i];
            if(idx >= 0 && idx < nb_iden) {
                tab_iden[idx].type = type_courant;
                printf("DEBUG: Variable '%s' type défini à %d\n", tab_iden[idx].nom, type_courant);
            }
        }
        
        // Vérifier s'il y a d'autres déclarations
        Dcl_prime();
    }
    // Sinon, rien (epsilon)
}

void Liste_id() {
    if(sym == ID) { 
        accepter(ID); 
        Liste_id_prime(); 
    }
    else {
        erreur("Identificateur attendu dans la liste de déclaration");
    }
}

void Liste_id_prime() {
    if(sym == VIRGULE) { 
        accepter(VIRGULE); 
        accepter(ID); 
        Liste_id_prime(); 
    }
}

void Type() {
    if(sym == INTEGER) { 
        type_courant = INTEGER; 
        accepter(INTEGER); 
    }
    else if(sym == CHAR) { 
        type_courant = CHAR; 
        accepter(CHAR); 
    }
    else {
        erreur("Type attendu (integer ou char)");
    }
}

void Inst_compose() {
    if(sym == BEGIN) { 
        accepter(BEGIN); 
        Inst(); 
        accepter(END); 
    }
    else {
        erreur("'begin' attendu");
    }
}

void Inst() { 
    Liste_inst(); 
}

void Liste_inst() { 
    I(); 
    Liste_inst_prime(); 
}

void Liste_inst_prime() { 
    if(sym == PV) { 
        accepter(PV); 
        I(); 
        Liste_inst_prime(); 
    } 
}

void I() {
    char code[200];
    
    if(sym == ID) {
        // Affectation : id := Exp_simple
        int var = symbole.att;
        
        // DEBUG: Check variable info
        if(var < 0 || var >= nb_iden) {
            printf("❌ ERREUR: Variable index %d hors limites (nb_iden=%d)\n", var, nb_iden);
            erreur("Variable non déclarée");
        }
        
        printf("DEBUG: Assignment to variable '%s' (index %d, type %d)\n", 
               tab_iden[var].nom, var, tab_iden[var].type);
        
        accepter(ID);
        accepter(OPAFF);
        
        // Calculer l'expression
        Exp_simple();
        
        // Vérification de type
        int type_var = tab_iden[var].type;
        printf("DEBUG: Checking compatibility - type_var=%d, type_exp=%d\n", type_var, type_exp);
        
        if(!compatible(type_var, type_exp)) {
            char msg[100];
            sprintf(msg, "Types incompatibles dans l'affectation de '%s' (var type=%d, exp type=%d)", 
                    tab_iden[var].nom, type_var, type_exp);
            erreur(msg);
        }
        
        // Générer l'affectation
        sprintf(code, "Valeurg @%d", var);
        emettre(code);
        emettre(":=");
    }
    else if(sym == IF) {
        // if Exp then I else I
        accepter(IF);
        Exp();
        
        int etiq_else = creer_etiq();
        int etiq_fin = creer_etiq();
        
        sprintf(code, "Allersifaux Etiq%d", etiq_else);
        emettre(code);
        
        accepter(THEN);
        I();
        
        sprintf(code, "Allera Etiq%d", etiq_fin);
        emettre(code);
        
        sprintf(code, "Etiq%d:", etiq_else);
        emettre(code);
        
        accepter(ELSE);
        I();
        
        sprintf(code, "Etiq%d:", etiq_fin);
        emettre(code);
    }
    else if(sym == WHILE) {
        // while Exp do I
        accepter(WHILE);
        
        int etiq_test = creer_etiq();
        int etiq_sortie = creer_etiq();
        
        sprintf(code, "Etiq%d:", etiq_test);
        emettre(code);
        
        Exp();
        
        sprintf(code, "Allersifaux Etiq%d", etiq_sortie);
        emettre(code);
        
        accepter(DO);
        I();
        
        sprintf(code, "Allera Etiq%d", etiq_test);
        emettre(code);
        
        sprintf(code, "Etiq%d:", etiq_sortie);
        emettre(code);
    }
    else if(sym == READ) {
        // read(id)
        accepter(READ);
        accepter(PO);
        
        if(sym != ID) erreur("Identificateur attendu dans read(...)");
        int var = symbole.att;
        accepter(ID);
        accepter(PF);
        
        emettre("Lire");
        sprintf(code, "Valeurg @%d", var);
        emettre(code);
        emettre(":=");
    }
    else if(sym == READLN) {
        // readln(id)
        accepter(READLN);
        accepter(PO);
        
        if(sym != ID) erreur("Identificateur attendu dans readln(...)");
        int var = symbole.att;
        accepter(ID);
        accepter(PF);
        
        emettre("LireLn");
        sprintf(code, "Valeurg @%d", var);
        emettre(code);
        emettre(":=");
    }
    else if(sym == WRITE) {
        // write(id)
        accepter(WRITE);
        accepter(PO);
        
        if(sym != ID) erreur("Identificateur attendu dans write(...)");
        int var = symbole.att;
        accepter(ID);
        accepter(PF);
        
        sprintf(code, "Valeurd @%d", var);
        emettre(code);
        emettre("Ecrire");
    }
    else if(sym == WRITELN) {
        // writeln(id)
        accepter(WRITELN);
        accepter(PO);
        
        if(sym != ID) erreur("Identificateur attendu dans writeln(...)");
        int var = symbole.att;
        accepter(ID);
        accepter(PF);
        
        sprintf(code, "Valeurd @%d", var);
        emettre(code);
        emettre("EcrireLn");
    }
    else if(sym == BEGIN) {
        // Bloc begin-end
        Inst_compose();
    }
    else {
        erreur("Instruction attendue (affectation, if, while, read, write, etc.)");
    }
}

void Exp() { 
    Exp_simple(); 
    Exp_prime(); 
}

void Exp_prime() {
    if(sym == OPREL) {
        int op = symbole.att;
        accepter(OPREL);
        Exp_simple();
        
        char code[100];
        switch(op) {
            case 1: strcpy(code, "Comparer-si-egal"); break;
            case 2: strcpy(code, "Comparer-si-diff"); break;
            case 3: strcpy(code, "Comparer-si-inf"); break;
            case 4: strcpy(code, "Comparer-si-infegal"); break;
            case 5: strcpy(code, "Comparer-si-sup"); break;
            case 6: strcpy(code, "Comparer-si-supegal"); break;
            default: strcpy(code, "Comparer-??"); break;
        }
        emettre(code);
    }
}

void Exp_simple() { 
    Terme(); 
    Exp_simple_prime(); 
}

void Exp_simple_prime() {
    if(sym == OPADD) {
        int op = symbole.att;
        accepter(OPADD);
        Terme();
        
        char code[10];
        switch(op) {
            case 1: strcpy(code, "+"); break;
            case 2: strcpy(code, "-"); break;
            case 3: strcpy(code, "||"); break;
            default: strcpy(code, "?"); break;
        }
        emettre(code);
        
        Exp_simple_prime();
    }
}

void Terme() { 
    Facteur(); 
    Terme_prime(); 
}

void Terme_prime() {
    if(sym == OPMUL) {
        int op = symbole.att;
        accepter(OPMUL);
        Facteur();
        
        char code[10];
        switch(op) {
            case 1: strcpy(code, "*"); break;
            case 2: strcpy(code, "/"); break;
            case 3: strcpy(code, "%"); break;
            case 4: strcpy(code, "&&"); break;
            default: strcpy(code, "?"); break;
        }
        emettre(code);
        
        Terme_prime();
    }
}

void Facteur() {
    char code[200];
    
    if(sym == ID) {
        int var = symbole.att;
        
        if(var < 0 || var >= nb_iden) {
            printf("❌ ERREUR: Variable index %d hors limites dans Facteur()\n", var);
            erreur("Variable non déclarée");
        }
        
        sprintf(code, "Valeurd @%d", var);
        emettre(code);
        
        type_exp = tab_iden[var].type;
        printf("DEBUG: Facteur ID '%s' - type_exp=%d\n", tab_iden[var].nom, type_exp);
        accepter(ID);
    }
    else if(sym == NB) {
        int valeur = symbole.att;
        
        sprintf(code, "Empiler %d", valeur);
        emettre(code);
        
        // IMPORTANT: NB est un type constant qui est compatible avec INTEGER
        type_exp = INTEGER;  // Pas NB (27) mais INTEGER (8)
        printf("DEBUG: Facteur NB %d - type_exp=%d\n", valeur, type_exp);
        accepter(NB);
    }
    else if(sym == PO) {
        accepter(PO);
        Exp_simple();
        accepter(PF);
    }
    else {
        erreur("Facteur attendu (identificateur, nombre ou expression parenthésée)");
    }
}
