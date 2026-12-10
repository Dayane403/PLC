#ifndef CAPACITE_H
#define CAPACITE_H

#include "creature.h"

#define TAILLE_DESCRIPTION 100
#define NB_CAPACITES_CATALOGUE_MAX 50

typedef struct Capacite Capacite;
struct Capacite
{
    char nom[TAILLE_NOM];
    char description[TAILLE_DESCRIPTION];
    TypeCreature type;
    int puissance;
    void (*effet)(Creature *attaquant, Creature *cible);
};

int enregistrer_capacite(const Capacite *cap);
const Capacite *trouver_capacite(const char *nom);

#endif