#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "combat_manager.h"

int CreerCombat(Combat * combat, Perso * perso1, Perso * perso2,
                Creature * creature_sauvage, TypeCombat type_combat) {
    if(combat == NULL || perso1 == NULL) {
        printf("Erreur avec le combat ou le joueur...\n");
        return 0;
    }
    if(type_combat == COMBAT_DRESSEUR && perso2 == NULL) {
        printf("Erreur : un combat de dresseur a besoin de deux perso.\n");
        return 0;
    }
    if(type_combat == COMBAT_SAUVAGE && creature_sauvage == NULL) {
        printf("Erreur : un combat sauvage a besoin d'une creature sauvage.\n");
        return 0;
    }

    combat->type = type_combat;
    combat->nb_round = 0;
    combat->joueur1 = perso1;
    combat->current_creature_joueur1 = GetCreatureReady(perso1);

    if(type_combat == COMBAT_SAUVAGE) {
        combat->joueur2 = NULL;
        combat->current_creature_joueur2 = creature_sauvage;
    }
    else {
        combat->joueur2 = perso2;
        combat->current_creature_joueur2 = GetCreatureReady(perso2);
    }

    if(combat->current_creature_joueur1 == NULL || combat->current_creature_joueur2 == NULL) {
        printf("Erreur : un des deux camps n'a aucune creature en etat de se battre.\n");
        return 0;
    }
    return 1;
}

Creature * GetCreatureReady(Perso * perso) {
    if(perso == NULL) {
        printf("Erreur avec le perso...\n");
        return NULL;
    }
    int i = 0;
    while(i < perso->nb_creature_equipe && EstKO(&perso->equipe_creature[i])) {
        i++;
    }
    if(i == perso->nb_creature_equipe) {
        printf("Aucune creature n'est disponible pour le combat.\n");
        return NULL;
    }
    return &perso->equipe_creature[i];
}

void InfligerDegats(Creature * cible, int degats) {
    if(cible == NULL) {
        printf("Erreur, cible introuvable...\n");
        return;
    }
    if(degats <= 0) {
        printf("L'attaque n'a pas fait de dégats.\n");
        return;
    }
    cible->pv -= degats;
    if(cible->pv < 0) {
        cible->pv = 0;
        return;
    }
}

int EstKO(const Creature * creature) {
    if(creature == NULL) {
        printf("Erreur, cible introuvable...\n");
        return 1;
    }
    return (creature->pv <= 0);
}

int CreatureAttaque(Combat * combat, Camp camp, int num_capacite) {
    Creature * attaquant = (camp == CAMP_JOUEUR) ? combat->current_creature_joueur1 : combat->current_creature_joueur2;
    Creature * cible     = (camp == CAMP_JOUEUR) ? combat->current_creature_joueur2 : combat->current_creature_joueur1;
    if (EstKO(attaquant) || num_capacite < 0 ||
        num_capacite >= attaquant->nb_capacites) {
        printf("L'attaquant est mort ou son attaque n'est pas trouvée.\n");
        return 0;
    }
    const Capacite * cap = trouver_capacite(attaquant->capacites[num_capacite]);
    if(cap == NULL) {
        printf("Capacite %s introuvable.\n", attaquant->capacites[num_capacite]);
        return 0;
    }
    cap->effet(attaquant, cible);
    return 1;
}

static int CombatTermine(const Combat * combat) {
    return EstKO(combat->current_creature_joueur1)
        || EstKO(combat->current_creature_joueur2);
}

static int Gagnant(const Combat * combat) {
    if (EstKO(combat->current_creature_joueur2))
        return CAMP_JOUEUR;
    return CAMP_ADVERSAIRE;
}

int CombatAuto(Combat * combat, int max_rounds) {
    while (!CombatTermine(combat)) {
        if (combat->nb_round >= max_rounds)
            return RESULTAT_LIMITE;
        combat->nb_round++;

        CreatureAttaque(combat, CAMP_JOUEUR, 0);
        if (CombatTermine(combat))
            break;
        CreatureAttaque(combat, CAMP_ADVERSAIRE, 0);
    }
    return Gagnant(combat);
}

int CombatJoueur(Combat * combat) {
    while (!CombatTermine(combat)) {
        AfficherEtatCombat(combat);
        RoundAction action = ChoseAction(combat);

        switch (action.type) {
        case CREATURE_ATK:
            if (!CreatureAttaque(combat, CAMP_JOUEUR, action.numero))
                continue;
            break;
        default:
            printf("Cette action n'est pas encore codee, choisis Attaquer.\n");
            continue;
        }

        combat->nb_round++;
        if (CombatTermine(combat))
            break;

        CreatureAttaque(combat, CAMP_ADVERSAIRE,
                        ChoixAdversaire(combat->current_creature_joueur2));
    }

    if (Gagnant(combat) == CAMP_JOUEUR)
        printf("\n%s a gagne le combat !\n", combat->current_creature_joueur1->nom);
    else
        printf("\n%s est KO, tu as perdu le combat.\n", combat->current_creature_joueur1->nom);
    return Gagnant(combat);
}

void AfficherEtatCombat(const Combat * combat) {
    const Creature * joueur = combat->current_creature_joueur1;
    const Creature * adversaire = combat->current_creature_joueur2;

    printf("\n===== Tour %d =====\n", combat->nb_round + 1);
    printf("%s%s (%s) : %d/%d PV\n",
           adversaire->nom, combat->type == COMBAT_SAUVAGE ? " sauvage" : "",
           nom_du_type(adversaire->type), adversaire->pv, adversaire->pv_max);
    printf("Ton %s (%s) : %d/%d PV\n",
           joueur->nom, nom_du_type(joueur->type), joueur->pv, joueur->pv_max);
}

static int LireEntier(int min, int max) {
    int valeur;
    int lu;
    int c;

    while (1) {
        printf("Ton choix (%d-%d) : ", min, max);
        lu = scanf("%d", &valeur);
        if (lu == EOF) {
            printf("\nFin de la saisie.\n");
            exit(EXIT_FAILURE);
        }
        while ((c = getchar()) != '\n' && c != EOF)
            ;
        if (lu == 1 && valeur >= min && valeur <= max)
            return valeur;
        printf("Choix invalide.\n");
    }
}

RoundAction ChoseAction(const Combat * combat) {
    RoundAction action;

    printf("1. Attaquer\n");
    printf("2. Changer de creature\n");
    printf("3. Fuir\n");
    printf("4. Recruter\n");

    switch (LireEntier(1, 4)) {
    case 1:
        action.type = CREATURE_ATK;
        action.numero = ChoseAttaque(combat->current_creature_joueur1);
        break;
    case 2:
        action.type = CREATURE_SWITCH;
        action.numero = -1;
        break;
    case 3:
        action.type = LEAVE_FIGHT;
        action.numero = -1;
        break;
    default:
        action.type = CREATURE_RECRUIT;
        action.numero = -1;
        break;
    }
    return action;
}

int ChoseAttaque(const Creature * creature) {
    if (creature->nb_capacites == 0) {
        printf("%s ne connait aucune capacite.\n", creature->nom);
        return -1;
    }

    printf("Capacites de %s :\n", creature->nom);
    for (int i = 0; i < creature->nb_capacites; i++)
        printf("  %d. %s\n", i + 1, creature->capacites[i]);

    return LireEntier(1, creature->nb_capacites) - 1;
}

int ChoixAdversaire(const Creature * creature) {
    if (creature->nb_capacites == 0)
        return -1;
    return rand() % creature->nb_capacites;
}

void CreatureSwitch(Combat * current_combat) {

}

void LeaveFight(Combat * current_combat) {

}

void CreatureRecruit(Combat * current_combat) {

}

void ChoseNextCreature(Perso * perso) {

}