/*
 * Test du combat automatique (etape 3 du plan du moteur de combat).
 *
 * Il faut :
 *   - CreatureAttaque corrigee (etape 1) ;
 *   - un trouver_capacite : bouchon_capacite.c (etape 2) en attendant
 *     le capacite.c du camarade.
 *
 * Les resultats attendus supposent la formule du bouchon pour Charge :
 *   degats = 5 + attaque - defense, minimum 1, PV jamais sous 0.
 *
 * Compilation :
 *   gcc -Wall -Wextra test_combat_auto.c combat_manager.c bouchon_capacite.c perso.c creature.c -o test_combat_auto
 */

#include <stdio.h>
#include <assert.h>
#include "combat_manager.h"

#define RESULTAT_LIMITE -1

/*
 * Chaque camp attaque avec sa capacite 0, le joueur en premier,
 * jusqu'au KO d'un des deux.
 * Renvoie CAMP_JOUEUR ou CAMP_ADVERSAIRE (le gagnant),
 * ou RESULTAT_LIMITE si max_rounds est atteint sans KO.
 */
static int combat_auto(Combat * combat, int max_rounds)
{
    while (!EstKO(combat->current_creature_joueur1)
           && !EstKO(combat->current_creature_joueur2)) {
        if (combat->nb_round >= max_rounds)
            return RESULTAT_LIMITE;
        combat->nb_round++;

        CreatureAttaque(combat, CAMP_JOUEUR, 0);
        if (EstKO(combat->current_creature_joueur2))
            break;
        CreatureAttaque(combat, CAMP_ADVERSAIRE, 0);
    }

    if (EstKO(combat->current_creature_joueur2))
        return CAMP_JOUEUR;
    return CAMP_ADVERSAIRE;
}

/* Flamby (40 PV, 12 att, 8 def) contre Aquali (45 PV, 10 att, 10 def) :
 * 7 degats de chaque cote, Aquali gagne au 6e tour avec 3 PV. */
static void test_aquali_gagne(void)
{
    Perso joueur;
    Creature flamby, aquali;
    Combat combat;

    printf("\n--- Flamby contre Aquali sauvage ---\n");
    CreerPerso(&joueur, "Guillaume");
    creer_flamby(&flamby);
    AddCreatureToTeam(&joueur, &flamby);
    creer_aquali(&aquali);

    assert(CreerCombat(&combat, &joueur, NULL, &aquali, COMBAT_SAUVAGE));
    assert(combat_auto(&combat, 100) == CAMP_ADVERSAIRE);
    assert(combat.nb_round == 6);
    assert(aquali.pv == 3);

    /* Le combat travaille sur la copie rangee dans l'equipe,
     * pas sur la variable flamby du test. */
    assert(joueur.equipe_creature[0].pv == 0);
    assert(flamby.pv == 40);

    /* Une creature KO ne peut plus attaquer. */
    assert(CreatureAttaque(&combat, CAMP_JOUEUR, 0) == 0);
    assert(aquali.pv == 3);
}

/* Flamby contre Flamby : 9 degats de chaque cote. Le joueur frappe
 * en premier, il gagne au 5e tour avec 4 PV. */
static void test_joueur_gagne(void)
{
    Perso joueur;
    Creature flamby, sauvage;
    Combat combat;

    printf("\n--- Flamby contre Flamby sauvage ---\n");
    CreerPerso(&joueur, "Guillaume");
    creer_flamby(&flamby);
    AddCreatureToTeam(&joueur, &flamby);
    creer_flamby(&sauvage);

    assert(CreerCombat(&combat, &joueur, NULL, &sauvage, COMBAT_SAUVAGE));
    assert(combat_auto(&combat, 100) == CAMP_JOUEUR);
    assert(combat.nb_round == 5);
    assert(sauvage.pv == 0);
    assert(joueur.equipe_creature[0].pv == 4);
}

/* Numeros de capacite hors limites et capacite absente du catalogue :
 * CreatureAttaque refuse et personne ne perd de PV. */
static void test_attaques_refusees(void)
{
    Perso joueur;
    Creature flamby, aquali;
    Combat combat;

    printf("\n--- Attaques refusees ---\n");
    CreerPerso(&joueur, "Guillaume");
    creer_flamby(&flamby);
    apprendre_capacite(&flamby, "Inconnue");  /* capacite numero 1 */
    AddCreatureToTeam(&joueur, &flamby);
    creer_aquali(&aquali);

    assert(CreerCombat(&combat, &joueur, NULL, &aquali, COMBAT_SAUVAGE));
    assert(CreatureAttaque(&combat, CAMP_JOUEUR, -1) == 0);
    assert(CreatureAttaque(&combat, CAMP_JOUEUR, 4) == 0);
    assert(CreatureAttaque(&combat, CAMP_JOUEUR, 2) == 0);  /* 2 capacites : 0 et 1 */
    assert(CreatureAttaque(&combat, CAMP_JOUEUR, 1) == 0);  /* "Inconnue" */
    assert(aquali.pv == 45);
    assert(joueur.equipe_creature[0].pv == 40);
}

/* Deux creatures sans aucune capacite : personne ne peut attaquer,
 * la limite de tours doit arreter la boucle. */
static void test_limite_de_tours(void)
{
    Perso joueur;
    Creature muet1, muet2;
    Combat combat;

    printf("\n--- Limite de tours ---\n");
    CreerPerso(&joueur, "Guillaume");
    creer_creature(&muet1, "Muet", TYPE_EAU, 20, 5, 5, 'M', "");
    AddCreatureToTeam(&joueur, &muet1);
    creer_creature(&muet2, "Muet sauvage", TYPE_FEU, 20, 5, 5, 'm', "");

    assert(CreerCombat(&combat, &joueur, NULL, &muet2, COMBAT_SAUVAGE));
    assert(combat_auto(&combat, 3) == RESULTAT_LIMITE);
    assert(combat.nb_round == 3);
    assert(muet2.pv == 20);
}

int main(void)
{
    test_aquali_gagne();
    test_joueur_gagne();
    test_attaques_refusees();
    test_limite_de_tours();

    printf("\nTous les tests du combat automatique passent.\n");
    return 0;
}
