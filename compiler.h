#ifndef COMPILER_H
#define COMPILER_H

#include <stdio.h>

#define PROGRAM 1
#define ID 2
#define PV 3
#define POINT 4
#define VAR 5
#define DEUXPOINTS 6
#define VIRGULE 7
#define INTEGER 8
#define CHAR 9
#define BEGIN 10
#define END 11
#define OPAFF 12
#define IF 13
#define THEN 14
#define ELSE 15
#define WHILE 16
#define DO 17
#define READ 18
#define READLN 19
#define WRITE 20
#define WRITELN 21
#define PO 22
#define PF 23
#define OPREL 24
#define OPADD 25
#define OPMUL 26
#define NB 27
#define FIN 100

typedef struct {
    int ul;
    int att;
} Token;

typedef struct {
    char nom[20];
    int type;
    int adresse;
} Identificateur;

extern FILE *fs;
extern FILE *fd;
extern Token symbole;
extern int sym;
extern int nb_iden;
extern Identificateur tab_iden[];

int analyLex(void);
int symbole_suivant(void);
void emettre(char* instruction);
void P(void);

#endif