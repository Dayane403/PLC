#include <stdio.h>
#include "progression.h"

int XpPourNiveauSuivant(const Creature * creature) {
    return creature->niveau * 10;
}

int XpGagnee(const Creature * vaincue) {
    return vaincue->niveau * 10;
}

void MonterNiveau(Creature * creature) {
    creature->niveau++;
    creature->pv_max += 3;
    creature->pv += 3;
    creature->attaque += 1;
    creature->defense += 1;
    printf("%s monte au niveau %d !\n", creature->nom, creature->niveau);
    verifier_apprentissages(creature);
}

void GagnerXP(Creature * creature, int xp) {
    if (creature == NULL || xp <= 0)
        return;
    creature->xp += xp;
    printf("%s gagne %d XP.\n", creature->nom, xp);
    while (creature->xp >= XpPourNiveauSuivant(creature)) {
        creature->xp -= XpPourNiveauSuivant(creature);
        MonterNiveau(creature);
    }
}

void SoignerEquipe(Perso * perso) {
    int i;
    for (i = 0; i < perso->nb_creature_equipe; i++)
        perso->equipe_creature[i].pv = perso->equipe_creature[i].pv_max;
}
