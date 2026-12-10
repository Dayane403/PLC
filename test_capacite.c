#include <stdio.h>
#include <assert.h>
#include "capacite.h"

static void effet_charge(Creature *attaquant, Creature *cible)
{
    int degats = 5 + attaquant->attaque - cible->defense;
    if (degats < 1)
        degats = 1;
    cible->pv -= degats;
    if (cible->pv < 0)
        cible->pv = 0;
}

int main(void)
{
    Creature flamby, aquali;
    Capacite charge = {"Charge", "Fonce sur l'adversaire.", TYPE_NORMAL, 5, effet_charge};

    creer_flamby(&flamby);
    creer_aquali(&aquali);

    assert(trouver_capacite("Inconnue") == NULL);
    assert(enregistrer_capacite(&charge) == 1);
    assert(enregistrer_capacite(&charge) == 0); /* doublon refusé */

    const Capacite *c = trouver_capacite("Charge");
    assert(c != NULL);
    c->effet(&flamby, &aquali);
    assert(aquali.pv == 38); /* 5 + 12 - 10 = 7 */

    /* apprentissage avec saut de niveaux */
    flamby.niveau = 10;
    verifier_apprentissages(&flamby);
    assert(flamby.nb_capacites == 3);

    assert(multiplicateur_type(TYPE_FEU, TYPE_PLANTE) == 200);
    assert(multiplicateur_type(TYPE_EAU, TYPE_FEU) == 200);
    assert(multiplicateur_type(TYPE_FEU, TYPE_EAU) == 50);

    printf("Tous les tests passent.\n");
    return 0;
}