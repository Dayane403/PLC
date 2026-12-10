#include <stdio.h>
#include <string.h>
#include "combat_manager.h"
#include "capacite.h"

static void effet_charge(Creature *attaquant, Creature *cible)
{
    int degats;
    degats = 5 + attaquant->attaque - cible->defense;
    if(degats < 1) {
        degats = 1;
    }
    cible->pv -= degats;
    if(cible->pv < 0) {
        cible->pv = 0;
    }
    printf("%s attaque avec Charge et enleve %dpv à %s.\n", attaquant->nom, degats, cible->nom);
    printf("%dpv restant pour %s.\n", cible->pv,cible->nom);
}

static const Capacite catalogue[] = {
    { .nom = "Charge", .description = "Fonce sur l'adversaire.", .effet = effet_charge },
    { .nom = "Pistolet a eau", .description = "Jet d'eau.", .type = TYPE_EAU, .puissance = 5, .effet = NULL }
};

const Capacite *trouver_capacite(const char *nom)
{
    int nb = sizeof(catalogue) / sizeof(catalogue[0]);

    for (int i = 0; i < nb; i++) {
        if (strcmp(catalogue[i].nom, nom) == 0)
            return &catalogue[i];
    }
    return NULL;
}