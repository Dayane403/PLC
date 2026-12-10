#ifndef CAPACITE_H
#define CAPACITE_H

struct Creature;

typedef struct Capacite Capacite;
struct Capacite{
    char nom[30];
    char description[100];
    void (*effet)(struct Creature *attaquant, struct Creature *cible);
} ;

const Capacite *trouver_capacite(const char *nom);

#endif