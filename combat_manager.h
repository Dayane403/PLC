#ifndef COMBAT_MANAGER_H
#define COMBAT_MANAGER_H
#include "creature.h"
#include "perso.h"
#include "capacite.h"

typedef enum TypeCombat TypeCombat;
enum TypeCombat {
    COMBAT_SAUVAGE,
    COMBAT_DRESSEUR
};

typedef enum TypeAction TypeAction;
enum TypeAction {
    CREATURE_ATK,
    CREATURE_SWITCH,
    LEAVE_FIGHT,
    CREATURE_RECRUIT
};

typedef struct RoundAction RoundAction;
struct RoundAction {
    TypeAction type;
    int numero;
};

#define RESULTAT_LIMITE -1
#define RESULTAT_FUITE -2
#define RESULTAT_RECRUE -3

typedef struct Combat Combat;
struct Combat {
    TypeCombat type;
    int nb_round;
    Perso * joueur1;
    Creature * current_creature_joueur1;
    Perso * joueur2;
    Creature * current_creature_joueur2;
};

typedef enum Camp Camp;
enum Camp {
    CAMP_JOUEUR,
    CAMP_ADVERSAIRE
};

int CreerCombat(Combat * combat, Perso * perso1, Perso * perso2, Creature * creature_sauvage, TypeCombat type_combat);
Creature * GetCreatureReady(Perso * perso);

int CreatureAttaque(Combat * combat, Camp camp, int num_capacite);
int CreatureSwitch(Combat * combat, Camp camp, int indice);
int LeaveFight(const Combat * combat);
int CreatureRecruit(Combat * combat);
int ChanceRecrutement(const Creature * sauvage);
int NbCreaturesDebout(const Perso * perso);

int CombatAuto(Combat * combat, int max_rounds);
int CombatJoueur(Combat * combat);

void AfficherEtatCombat(const Combat * combat);
RoundAction ChoseAction(const Combat * combat);
int ChoseAttaque(const Creature * creature);
int ChoixAdversaire(const Creature * creature);
int ChoseNextCreature(const Perso * perso, const Creature * actuelle);

void InfligerDegats(Creature * cible, int degats);
int EstKO(const Creature * creature);
int LireEntier(int min, int max);

void ViderLigne(void);
void FinDeSaisie(void);
#endif