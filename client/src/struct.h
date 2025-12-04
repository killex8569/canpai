#ifndef STRUCT_H

typedef struct {
    int id = 0;
} Hello;

typedef struct {
    int id = 1;
} Welcome;

typedef struct {
    int id = 2;
} Stand_by;

typedef struct {
    int id = 3;
    char nomJoueur[8];
} Begin;

typedef struct {
    int id = 4;
} Give_tour;

typedef struct {
    int id = 5;
    int move;
} Move;

typedef struct {
    int id = 6;
    char plateau[13];
} MAJ;

typedef struct {
    int id = 7;
    char vainqueur[25];
} Finish;

typedef struct {
    int id = 8;
} Deco;

typedef struct {
    int id = 9;
} Give_up;

#endif