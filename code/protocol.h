#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

#define NAME_LEN 8
#define PLATEAU_LEN 13
#define WINNER_LEN 25

typedef enum {
    MSG_HELLO = 0,
    MSG_WELCOME = 1,
    MSG_STAND_BY = 2,
    MSG_BEGIN = 3,
    MSG_GIVE_TOUR = 4,
    MSG_MOVE = 5,
    MSG_MAJ = 6,
    MSG_FINISH = 7,
    MSG_DECO = 8,
    MSG_GIVE_UP = 9
} MessageId;

typedef struct {
    int id;
} HelloMsg;

typedef struct {
    int id;
    int player;
} WelcomeMsg;

typedef struct {
    int id;
} StandByMsg;

typedef struct {
    int id;
    char nomJoueur[NAME_LEN];
} BeginMsg;

typedef struct {
    int id;
} GiveTourMsg;

typedef struct {
    int id;
    int move;
} MoveMsg;

typedef struct {
    int id;
    int remaining;
    int lastMove;
    char plateau[PLATEAU_LEN];
} MajMsg;

typedef struct {
    int id;
    char vainqueur[WINNER_LEN];
} FinishMsg;

typedef struct {
    int id;
} DecoMsg;

typedef struct {
    int id;
} GiveUpMsg;

#endif
