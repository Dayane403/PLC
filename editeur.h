#ifndef EDITEUR_H
#define EDITEUR_H

#include "carte.h"

int editeur_nouvelle(Carte *carte, int largeur, int hauteur, int niveau_min);
int editeur_placer(Carte *carte, int x, int y, char bloc);
int editeur_sauvegarder(const Carte *carte, const char *chemin);

#endif
