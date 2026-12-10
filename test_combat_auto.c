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

static void test_relais_equipe(void)
{
    Perso joueur;
    Creature flamby, aquali;
    Combat combat;

    printf("\n--- Relais dans l'equipe ---\n");
    CreerPerso(&joueur, "Guillaume");
    creer_flamby(&flamby);
    AddCreatureToTeam(&joueur, &flamby);
    AddCreatureToTeam(&joueur, &flamby);
    creer_aquali(&aquali);

    assert(CreerCombat(&combat, &joueur, NULL, &aquali, COMBAT_SAUVAGE));
    assert(CombatAuto(&combat, 100) == CAMP_JOUEUR);
    assert(combat.nb_round == 7);
    assert(joueur.equipe_creature[0].pv == 0);
    assert(joueur.equipe_creature[1].pv == 40);
    assert(combat.current_creature_joueur1 == &joueur.equipe_creature[1]);
    assert(aquali.pv == 0);
}

static void test_combat_dresseur(void)
{
    Perso joueur, dresseur;
    Creature flamby;
    Combat combat;

    printf("\n--- Combat de dresseur ---\n");
    CreerPerso(&joueur, "Guillaume");
    CreerPerso(&dresseur, "Dresseur");
    creer_flamby(&flamby);
    AddCreatureToTeam(&joueur, &flamby);
    AddCreatureToTeam(&dresseur, &flamby);
    AddCreatureToTeam(&dresseur, &flamby);

    assert(CreerCombat(&combat, &joueur, &dresseur, NULL, COMBAT_DRESSEUR));
    assert(CombatAuto(&combat, 100) == CAMP_ADVERSAIRE);
    assert(combat.nb_round == 6);
    assert(dresseur.equipe_creature[0].pv == 0);
    assert(dresseur.equipe_creature[1].pv == 31);
    assert(joueur.equipe_creature[0].pv == 0);
}

static void test_changer_de_creature(void)
{
    Perso joueur;
    Creature flamby, aquali, feuillu, sauvage;
    Combat combat;

    printf("\n--- Changer de creature ---\n");
    CreerPerso(&joueur, "Guillaume");
    creer_flamby(&flamby);
    creer_aquali(&aquali);
    creer_feuillu(&feuillu);
    AddCreatureToTeam(&joueur, &flamby);
    AddCreatureToTeam(&joueur, &aquali);
    AddCreatureToTeam(&joueur, &feuillu);
    joueur.equipe_creature[2].pv = 0;
    creer_flamby(&sauvage);

    assert(CreerCombat(&combat, &joueur, NULL, &sauvage, COMBAT_SAUVAGE));
    assert(NbCreaturesDebout(&joueur) == 2);
    assert(CreatureSwitch(&combat, CAMP_JOUEUR, 0) == 0);
    assert(CreatureSwitch(&combat, CAMP_JOUEUR, 2) == 0);
    assert(CreatureSwitch(&combat, CAMP_JOUEUR, 3) == 0);
    assert(CreatureSwitch(&combat, CAMP_JOUEUR, -1) == 0);
    assert(CreatureSwitch(&combat, CAMP_ADVERSAIRE, 0) == 0);
    assert(combat.current_creature_joueur1 == &joueur.equipe_creature[0]);
    assert(CreatureSwitch(&combat, CAMP_JOUEUR, 1) == 1);
    assert(combat.current_creature_joueur1 == &joueur.equipe_creature[1]);
}

static void test_fuite(void)
{
    Perso joueur, dresseur;
    Creature flamby, sauvage;
    Combat combat;

    printf("\n--- Fuite ---\n");
    CreerPerso(&joueur, "Guillaume");
    CreerPerso(&dresseur, "Dresseur");
    creer_flamby(&flamby);
    AddCreatureToTeam(&joueur, &flamby);
    AddCreatureToTeam(&dresseur, &flamby);
    creer_aquali(&sauvage);

    assert(CreerCombat(&combat, &joueur, NULL, &sauvage, COMBAT_SAUVAGE));
    assert(LeaveFight(&combat) == 1);
    assert(CreerCombat(&combat, &joueur, &dresseur, NULL, COMBAT_DRESSEUR));
    assert(LeaveFight(&combat) == 0);
}

static void test_recrutement(void)
{
    Perso joueur, dresseur;
    Creature flamby, aquali, gros;
    Combat combat;

    printf("\n--- Recrutement ---\n");
    creer_aquali(&aquali);
    assert(ChanceRecrutement(&aquali) == 10);
    aquali.pv = 22;
    assert(ChanceRecrutement(&aquali) == 52);
    aquali.pv = 1;
    assert(ChanceRecrutement(&aquali) == 98);

    CreerPerso(&joueur, "Guillaume");
    CreerPerso(&dresseur, "Dresseur");
    creer_flamby(&flamby);
    AddCreatureToTeam(&joueur, &flamby);
    AddCreatureToTeam(&dresseur, &flamby);
    assert(CreerCombat(&combat, &joueur, &dresseur, NULL, COMBAT_DRESSEUR));
    assert(CreatureRecruit(&combat) == -1);

    creer_creature(&gros, "Gros", TYPE_EAU, 200, 5, 5, 'G', "");
    gros.pv = 1;
    assert(ChanceRecrutement(&gros) == 100);
    assert(CreerCombat(&combat, &joueur, NULL, &gros, COMBAT_SAUVAGE));
    assert(CreatureRecruit(&combat) == 1);
    assert(joueur.nb_creature_equipe == 2);
    assert(joueur.equipe_creature[1].pv == 1);

    while (joueur.nb_creature_equipe < NB_CREATURE_MAX)
        AddCreatureToTeam(&joueur, &flamby);
    assert(CreerCombat(&combat, &joueur, NULL, &gros, COMBAT_SAUVAGE));
    assert(CreatureRecruit(&combat) == 1);
    assert(joueur.nb_creature_stockage == 1);

    joueur.nb_creature_stockage = NB_CREATURE_STOCKAGE_MAX;
    assert(CreatureRecruit(&combat) == -1);
}

static int degats_pistolet_a_eau(Creature * cible)
{
    Perso joueur;
    Creature aquali;
    Combat combat;
    int pv_avant = cible->pv;

    CreerPerso(&joueur, "Guillaume");
    creer_aquali(&aquali);
    apprendre_capacite(&aquali, "Pistolet a eau");
    AddCreatureToTeam(&joueur, &aquali);
    assert(CreerCombat(&combat, &joueur, NULL, cible, COMBAT_SAUVAGE));
    assert(CreatureAttaque(&combat, CAMP_JOUEUR, 1) == 1);
    return pv_avant - cible->pv;
}

static void test_types(void)
{
    Creature flamby, feuillu, aquali;

    printf("\n--- Types ---\n");
    creer_flamby(&flamby);
    creer_feuillu(&feuillu);
    creer_aquali(&aquali);
    assert(degats_pistolet_a_eau(&flamby) == 14);
    assert(degats_pistolet_a_eau(&feuillu) == 1);
    assert(degats_pistolet_a_eau(&aquali) == 5);
}

int main(void)
{
    test_aquali_gagne();
    test_joueur_gagne();
    test_attaques_refusees();
    test_limite_de_tours();
    test_choix_adversaire();
    test_relais_equipe();
    test_combat_dresseur();
    test_changer_de_creature();
    test_fuite();
    test_recrutement();
    test_types();

    printf("\nTous les tests du combat automatique passent.\n");
    return 0;
}
