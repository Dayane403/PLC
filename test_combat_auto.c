#include <stdio.h>
#include <assert.h>
#include "combat_manager.h"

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
    assert(CombatAuto(&combat, 100) == CAMP_ADVERSAIRE);
    assert(combat.nb_round == 6);
    assert(aquali.pv == 3);

    assert(joueur.equipe_creature[0].pv == 0);
    assert(flamby.pv == 40);

    assert(CreatureAttaque(&combat, CAMP_JOUEUR, 0) == 0);
    assert(aquali.pv == 3);
}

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
    assert(CombatAuto(&combat, 100) == CAMP_JOUEUR);
    assert(combat.nb_round == 5);
    assert(sauvage.pv == 0);
    assert(joueur.equipe_creature[0].pv == 4);
}

static void test_attaques_refusees(void)
{
    Perso joueur;
    Creature flamby, aquali;
    Combat combat;

    printf("\n--- Attaques refusees ---\n");
    CreerPerso(&joueur, "Guillaume");
    creer_flamby(&flamby);
    apprendre_capacite(&flamby, "Inconnue");
    AddCreatureToTeam(&joueur, &flamby);
    creer_aquali(&aquali);

    assert(CreerCombat(&combat, &joueur, NULL, &aquali, COMBAT_SAUVAGE));
    assert(CreatureAttaque(&combat, CAMP_JOUEUR, -1) == 0);
    assert(CreatureAttaque(&combat, CAMP_JOUEUR, 4) == 0);
    assert(CreatureAttaque(&combat, CAMP_JOUEUR, 2) == 0);
    assert(CreatureAttaque(&combat, CAMP_JOUEUR, 1) == 0);
    assert(aquali.pv == 45);
    assert(joueur.equipe_creature[0].pv == 40);
}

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
    assert(CombatAuto(&combat, 3) == RESULTAT_LIMITE);
    assert(combat.nb_round == 3);
    assert(muet2.pv == 20);
}

static void test_choix_adversaire(void)
{
    Creature flamby, muet;
    int vus[NB_CAPACITES_MAX] = {0};

    printf("\n--- Choix de l'adversaire ---\n");
    creer_flamby(&flamby);
    apprendre_capacite(&flamby, "Flammeche");
    apprendre_capacite(&flamby, "Lance-flammes");

    for (int i = 0; i < 1000; i++) {
        int choix = ChoixAdversaire(&flamby);
        assert(choix >= 0 && choix < 3);
        vus[choix]++;
    }
    assert(vus[0] > 0 && vus[1] > 0 && vus[2] > 0);

    creer_creature(&muet, "Muet", TYPE_EAU, 20, 5, 5, 'M', "");
    assert(ChoixAdversaire(&muet) == -1);
}

int main(void)
{
    test_aquali_gagne();
    test_joueur_gagne();
    test_attaques_refusees();
    test_limite_de_tours();
    test_choix_adversaire();

    printf("\nTous les tests du combat automatique passent.\n");
    return 0;
}
