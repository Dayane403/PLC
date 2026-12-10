#include <stdio.h>
#include "capacite.h"

#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif

static void effet_charge(Creature *attaquant, Creature *cible)
{
    int degats = 5 + attaquant->attaque - cible->defense;
    if (degats < 1)
        degats = 1;
    cible->pv -= degats;
    if (cible->pv < 0)
        cible->pv = 0;
    printf("%s utilise Charge : %d degats !\n", attaquant->nom, degats);
}

EXPORT void charger_capacite(Capacite *cap)
{
    snprintf(cap->nom, TAILLE_NOM, "%s", "Charge");
    snprintf(cap->description, TAILLE_DESCRIPTION, "%s", "Fonce sur l'adversaire.");
    cap->type = TYPE_NORMAL;
    cap->puissance = 5;
    cap->effet = effet_charge;
}