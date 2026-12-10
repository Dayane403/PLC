#include <stdio.h>
#include <string.h>
#include "plugin_loader.h"
#include "capacite.h"

#ifdef _WIN32
#include <windows.h>
typedef HMODULE Lib;
#define EXT ".dll"
#else
#include <dlfcn.h>
typedef void *Lib;
#define EXT ".so"
#endif

#define NB_LIBS_MAX 100

static Lib libs_ouvertes[NB_LIBS_MAX];
static int nb_libs = 0;

static Lib ouvrir_lib(const char *chemin)
{
#ifdef _WIN32
    Lib lib = LoadLibraryA(chemin);
    if (lib == NULL)
        printf("Erreur : impossible de charger %s\n", chemin);
#else
    Lib lib = dlopen(chemin, RTLD_NOW);
    if (lib == NULL)
        printf("Erreur : %s\n", dlerror());
#endif
    return lib;
}

static void fermer_lib(Lib lib)
{
#ifdef _WIN32
    FreeLibrary(lib);
#else
    dlclose(lib);
#endif
}

int charger_plugin_creature(const char *chemin, Creature *c)
{
    void (*fonction)(Creature *);
    Lib lib = ouvrir_lib(chemin);
    if (lib == NULL)
        return 0;

#ifdef _WIN32
    fonction = (void (*)(Creature *))GetProcAddress(lib, "charger_creature");
#else
    fonction = (void (*)(Creature *))dlsym(lib, "charger_creature");
#endif

    if (fonction == NULL)
    {
        printf("Erreur : charger_creature introuvable dans %s\n", chemin);
        fermer_lib(lib); /* correction de la fuite */
        return 0;
    }

    fonction(c);
    fermer_lib(lib); /* ok : la creature est recopiee */
    return 1;
}

int charger_plugin_capacite(const char *chemin)
{
    void (*fonction)(Capacite *);
    Capacite cap;
    Lib lib;

    if (nb_libs >= NB_LIBS_MAX)
        return 0;
    lib = ouvrir_lib(chemin);
    if (lib == NULL)
        return 0;

#ifdef _WIN32
    fonction = (void (*)(Capacite *))GetProcAddress(lib, "charger_capacite");
#else
    fonction = (void (*)(Capacite *))dlsym(lib, "charger_capacite");
#endif

    if (fonction == NULL)
    {
        printf("Erreur : charger_capacite introuvable dans %s\n", chemin);
        fermer_lib(lib);
        return 0;
    }

    fonction(&cap);
    if (!enregistrer_capacite(&cap))
    {
        fermer_lib(lib);
        return 0;
    }
    /* NE PAS fermer : cap.effet pointe dans la bibliotheque */
    libs_ouvertes[nb_libs] = lib;
    nb_libs++;
    return 1;
}

void decharger_plugins(void)
{
    for (int i = 0; i < nb_libs; i++)
        fermer_lib(libs_ouvertes[i]);
    nb_libs = 0;
}

/* Fichier : une ligne = "creature nom" ou "capacite nom". Retourne le nb de creatures chargees */
int charger_liste_plugins(const char *fichier_liste, Creature modeles[], int max_modeles)
{
    FILE *f = fopen(fichier_liste, "r");
    char genre[20], nom[50], chemin[120];
    int nb_modeles = 0;

    if (f == NULL)
    {
        printf("Erreur : impossible d'ouvrir %s\n", fichier_liste);
        return 0;
    }
    while (fscanf(f, "%19s %49s", genre, nom) == 2)
    {
        snprintf(chemin, sizeof(chemin), "plugins/%s%s", nom, EXT);
        if (strcmp(genre, "creature") == 0)
        {
            if (nb_modeles < max_modeles && charger_plugin_creature(chemin, &modeles[nb_modeles]))
                nb_modeles++;
        }
        else if (strcmp(genre, "capacite") == 0)
            charger_plugin_capacite(chemin);
        else
            printf("Ligne ignoree : %s %s\n", genre, nom);
    }
    fclose(f);
    return nb_modeles;
}