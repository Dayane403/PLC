#include <stdio.h>
#include <assert.h>
#include "progression.h"

static void test_seuils(void)
{
    Creature flamby;

    printf("\n--- Seuils d'XP ---\n");
    creer_flamby(&flamby);
    assert(XpPourNiveauSuivant(&flamby) == 10);
    flamby.niveau = 3;
    assert(XpGagnee(&flamby) == 30);
}

static void test_un_niveau(void)
{
    Creature flamby;

    printf("\n--- Un niveau ---\n");
    creer_flamby(&flamby);
    GagnerXP(&flamby, 5);
    assert(flamby.niveau == 1 && flamby.xp == 5);
    GagnerXP(&flamby, 5);
    assert(flamby.niveau == 2 && flamby.xp == 0);
    assert(flamby.pv_max == 43 && flamby.pv == 43);
    assert(flamby.attaque == 13 && flamby.defense == 9);
    GagnerXP(&flamby, 0);
    GagnerXP(&flamby, -4);
    assert(flamby.niveau == 2 && flamby.xp == 0);
}

static void test_plusieurs_niveaux(void)
{
    Creature flamby;

    printf("\n--- Plusieurs niveaux d'un coup ---\n");
    creer_flamby(&flamby);
    GagnerXP(&flamby, 105);
    assert(flamby.niveau == 5 && flamby.xp == 5);
    assert(flamby.pv_max == 52);
    assert(flamby.nb_capacites == 2);
}

static void test_soin(void)
{
    Perso joueur;
    Creature flamby, aquali;

    printf("\n--- Soin de l'equipe ---\n");
    CreerPerso(&joueur, "Guillaume");
    creer_flamby(&flamby);
    creer_aquali(&aquali);
    AddCreatureToTeam(&joueur, &flamby);
    AddCreatureToTeam(&joueur, &aquali);
    joueur.equipe_creature[0].pv = 0;
    joueur.equipe_creature[1].pv = 10;
    SoignerEquipe(&joueur);
    assert(joueur.equipe_creature[0].pv == 40);
    assert(joueur.equipe_creature[1].pv == 45);
}

int main(void)
{
    test_seuils();
    test_un_niveau();
    test_plusieurs_niveaux();
    test_soin();

    printf("\nTous les tests de progression passent.\n");
    return 0;
}
