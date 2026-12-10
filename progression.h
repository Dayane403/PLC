#ifndef PROGRESSION_H
#define PROGRESSION_H
#include "creature.h"
#include "perso.h"

int XpPourNiveauSuivant(const Creature * creature);
int XpGagnee(const Creature * vaincue);
void MonterNiveau(Creature * creature);
void GagnerXP(Creature * creature, int xp);
void SoignerEquipe(Perso * perso);

#endif
