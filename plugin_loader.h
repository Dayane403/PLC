#ifndef PLUGIN_LOADER_H
#define PLUGIN_LOADER_H

#include "creature.h"

int charger_plugin_creature(const char *chemin, Creature *c);
int charger_plugin_capacite(const char *chemin);
void decharger_plugins(void);
int charger_liste_plugins(const char *fichier_liste, Creature modeles[], int max_modeles);

#endif