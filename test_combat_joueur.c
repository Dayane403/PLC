#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "combat_manager.h"

int main(void)
{
    Perso joueur;
    Creature flamby, aquali;
    Combat combat;

    srand(time(NULL));

    CreerPerso(&joueur, "Guillaume");
    creer_flamby(&flamby);
    flamby.niveau = 5;
    verifier_apprentissages(&flamby);
    AddCreatureToTeam(&joueur, &flamby);
    creer_aquali(&aquali);

    if (!CreerCombat(&combat, &joueur, NULL, &aquali, COMBAT_SAUVAGE))
        return 1;

    printf("\nUn %s sauvage apparait !\n", aquali.nom);
    CombatJoueur(&combat);
    return 0;
}
