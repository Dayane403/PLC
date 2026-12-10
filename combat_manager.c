#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "combat_manager.h"
#include "progression.h"

 void ViderLigne(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

 void FinDeSaisie(void) {
    printf("\nFin de la saisie.\n");
    exit(EXIT_FAILURE);
}

int LireEntier(int min, int max) {
    int valeur;
    int lu;

    while (1) {
        printf("Ton choix (%d-%d) : ", min, max);
        lu = scanf("%d", &valeur);
        if (lu == EOF)
            FinDeSaisie();
        ViderLigne();
        if (lu == 1 && valeur >= min && valeur <= max)
            return valeur;
        printf("Choix invalide.\n");
    }
}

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

    if (cap->effet != NULL) {
        cap->effet(attaquant, cible);
        return 1;
    }

    int multiplicateur = multiplicateur_type(cap->type, cible->type);
    int degats = cap->puissance + attaquant->attaque - cible->defense;
    if (degats < 1)
        degats = 1;
    degats = degats * multiplicateur / 100;
    if (degats < 1)
        degats = 1;

    printf("%s utilise %s !\n", attaquant->nom, cap->nom);
    if (multiplicateur > 100)
        printf("C'est super efficace !\n");
    else if (multiplicateur < 100)
        printf("Ce n'est pas tres efficace...\n");
    InfligerDegats(cible, degats);
    printf("%s perd %d PV (%d/%d).\n", cible->nom, degats, cible->pv, cible->pv_max);
    return 1;
}

int NbCreaturesDebout(const Perso * perso) {
    int nb = 0;
    int i;
    if (perso == NULL)
        return 0;
    for (i = 0; i < perso->nb_creature_equipe; i++)
        if (!EstKO(&perso->equipe_creature[i]))
            nb++;
    return nb;
}

int PremiereDebout(const Perso * perso) {
    int i;
    for (i = 0; i < perso->nb_creature_equipe; i++)
        if (!EstKO(&perso->equipe_creature[i]))
            return i;
    return -1;
}

int CreatureSwitch(Combat * combat, Camp camp, int indice) {
    Perso * perso = (camp == CAMP_JOUEUR) ? combat->joueur1 : combat->joueur2;
    Creature ** actuelle = (camp == CAMP_JOUEUR) ? &combat->current_creature_joueur1 : &combat->current_creature_joueur2;

    if (perso == NULL || indice < 0 || indice >= perso->nb_creature_equipe)
        return 0;
    Creature * nouvelle = &perso->equipe_creature[indice];
    if (EstKO(nouvelle) || nouvelle == *actuelle)
        return 0;

    if (!EstKO(*actuelle))
        printf("%s, reviens !\n", (*actuelle)->nom);
    *actuelle = nouvelle;
    if (camp == CAMP_JOUEUR)
        printf("Vas-y %s !\n", nouvelle->nom);
    else
        printf("%s envoie %s !\n", perso->nom, nouvelle->nom);
    return 1;
}

int LeaveFight(const Combat * combat) {
    if (combat->type != COMBAT_SAUVAGE) {
        printf("Impossible de fuir un combat de dresseur !\n");
        return 0;
    }
    printf("Tu prends la fuite !\n");
    return 1;
}

int ChanceRecrutement(const Creature * sauvage) {
    int chance = 100 - 100 * sauvage->pv / sauvage->pv_max;
    if (chance < 10)
        chance = 10;
    return chance;
}

int CreatureRecruit(Combat * combat) {
    Perso * joueur = combat->joueur1;
    Creature * sauvage = combat->current_creature_joueur2;

    if (combat->type != COMBAT_SAUVAGE) {
        printf("On ne peut pas recruter la creature d'un dresseur !\n");
        return -1;
    }
    if (joueur->nb_creature_equipe >= NB_CREATURE_MAX
        && joueur->nb_creature_stockage >= NB_CREATURE_STOCKAGE_MAX) {
        printf("Plus de place dans ton equipe ni dans ton stockage.\n");
        return -1;
    }

    printf("Tu tentes de recruter %s (%d %% de chances)...\n", sauvage->nom, ChanceRecrutement(sauvage));
    if (rand() % 100 >= ChanceRecrutement(sauvage)) {
        printf("%s refuse de te suivre !\n", sauvage->nom);
        return 0;
    }

    printf("%s rejoint %s !\n", sauvage->nom, joueur->nom);
    if (!AddCreatureToTeam(joueur, sauvage))
        AddCreatureToStockage(joueur, sauvage);
    return 1;
}

int CombatTermine(const Combat * combat) {
    return EstKO(combat->current_creature_joueur1)
        || EstKO(combat->current_creature_joueur2);
}

int Gagnant(const Combat * combat) {
    if (EstKO(combat->current_creature_joueur2))
        return CAMP_JOUEUR;
    return CAMP_ADVERSAIRE;
}

void RemplacerAuto(Combat * combat, Camp camp) {
    Perso * perso = (camp == CAMP_JOUEUR) ? combat->joueur1 : combat->joueur2;
    if (perso != NULL && NbCreaturesDebout(perso) > 0)
        CreatureSwitch(combat, camp, PremiereDebout(perso));
}

int CombatAuto(Combat * combat, int max_rounds) {
    while (!CombatTermine(combat)) {
        if (combat->nb_round >= max_rounds)
            return RESULTAT_LIMITE;
        combat->nb_round++;

        CreatureAttaque(combat, CAMP_JOUEUR, 0);
        if (EstKO(combat->current_creature_joueur2)) {
            RemplacerAuto(combat, CAMP_ADVERSAIRE);
            continue;
        }
        CreatureAttaque(combat, CAMP_ADVERSAIRE, 0);
        if (EstKO(combat->current_creature_joueur1))
            RemplacerAuto(combat, CAMP_JOUEUR);
    }
    return Gagnant(combat);
}

void RemplacerJoueur(Combat * combat) {
    if (NbCreaturesDebout(combat->joueur1) == 0)
        return;
    printf("%s est KO ! Choisis une autre creature.\n", combat->current_creature_joueur1->nom);
    CreatureSwitch(combat, CAMP_JOUEUR,
                   ChoseNextCreature(combat->joueur1, combat->current_creature_joueur1));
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
        case CREATURE_SWITCH:
            if (!CreatureSwitch(combat, CAMP_JOUEUR, action.numero))
                continue;
            break;
        case LEAVE_FIGHT:
            if (!LeaveFight(combat))
                continue;
            return RESULTAT_FUITE;
        case CREATURE_RECRUIT: {
            int resultat = CreatureRecruit(combat);
            if (resultat == -1)
                continue;
            if (resultat == 1)
                return RESULTAT_RECRUE;
            break;
        }
        }

        combat->nb_round++;

        if (EstKO(combat->current_creature_joueur2)) {
            printf("%s est KO !\n", combat->current_creature_joueur2->nom);
            GagnerXP(combat->current_creature_joueur1, XpGagnee(combat->current_creature_joueur2));
            RemplacerAuto(combat, CAMP_ADVERSAIRE);
            continue;
        }

        CreatureAttaque(combat, CAMP_ADVERSAIRE,
                        ChoixAdversaire(combat->current_creature_joueur2));
        if (EstKO(combat->current_creature_joueur1))
            RemplacerJoueur(combat);
    }

    if (Gagnant(combat) == CAMP_JOUEUR)
        printf("\nTu as gagne le combat !\n");
    else
        printf("\nToute ton equipe est KO, tu as perdu le combat.\n");
    return Gagnant(combat);
}

void AfficherEtatCombat(const Combat * combat) {
    const Creature * joueur = combat->current_creature_joueur1;
    const Creature * adversaire = combat->current_creature_joueur2;

    printf("\n===== Tour %d =====\n", combat->nb_round + 1);
    printf("%s%s N.%d (%s) : %d/%d PV\n",
           adversaire->nom, combat->type == COMBAT_SAUVAGE ? " sauvage" : "",
           adversaire->niveau, nom_du_type(adversaire->type), adversaire->pv, adversaire->pv_max);
    printf("Ton %s N.%d (%s) : %d/%d PV\n",
           joueur->nom, joueur->niveau, nom_du_type(joueur->type), joueur->pv, joueur->pv_max);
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
        action.numero = ChoseNextCreature(combat->joueur1, combat->current_creature_joueur1);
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
    int i;
    printf("Capacites de %s :\n", creature->nom);
    for (i = 0; i < creature->nb_capacites; i++)
        printf("  %d. %s\n", i + 1, creature->capacites[i]);

    return LireEntier(1, creature->nb_capacites) - 1;
}

int ChoixAdversaire(const Creature * creature) {
    if (creature->nb_capacites == 0)
        return -1;
    return rand() % creature->nb_capacites;
}

int ChoseNextCreature(const Perso * perso, const Creature * actuelle) {
    int disponibles = 0;
    int i;
    for (i = 0; i < perso->nb_creature_equipe; i++) {
        const Creature * c = &perso->equipe_creature[i];
        if (!EstKO(c) && c != actuelle)
            disponibles++;
    }
    if (disponibles == 0) {
        printf("Aucune autre creature n'est en etat de se battre.\n");
        return -1;
    }
    printf("Equipe de %s :\n", perso->nom);
    for (i = 0; i < perso->nb_creature_equipe; i++) {
        const Creature * c = &perso->equipe_creature[i];
        printf("  %d. %s N.%d (%s) %d/%d PV%s\n", i + 1, c->nom, c->niveau,
               nom_du_type(c->type), c->pv, c->pv_max,
               EstKO(c) ? " KO" : (c == actuelle ? " en combat" : ""));
    }

    while (1) {
        int indice = LireEntier(1, perso->nb_creature_equipe) - 1;
        const Creature * c = &perso->equipe_creature[indice];
        if (!EstKO(c) && c != actuelle)
            return indice;
        printf("Cette creature ne peut pas aller au combat.\n");
    }
}
