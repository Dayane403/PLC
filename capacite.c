#include <string.h>
#include "capacite.h"

static Capacite catalogue[NB_CAPACITES_CATALOGUE_MAX];
static int nb_catalogue = 0;

const Capacite *trouver_capacite(const char *nom)
{
    if (nom == NULL)
        return NULL;
    for (int i = 0; i < nb_catalogue; i++)
    {
        if (strcmp(catalogue[i].nom, nom) == 0)
            return &catalogue[i];
    }
    return NULL;
}

int enregistrer_capacite(const Capacite *cap)
{
    if (cap == NULL || nb_catalogue >= NB_CAPACITES_CATALOGUE_MAX)
        return 0;
    if (trouver_capacite(cap->nom) != NULL)
        return 0;
    catalogue[nb_catalogue] = *cap;
    nb_catalogue++;
    return 1;
}