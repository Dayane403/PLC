#include <stdio.h>
#include <string.h>
#include "editeur.h"

int editeur_nouvelle(Carte *carte, int largeur, int hauteur, int niveau_min) {
    if (carte == NULL || largeur < 3 || largeur > CARTE_LARGEUR_MAX
        || hauteur < 3 || hauteur > CARTE_HAUTEUR_MAX || niveau_min < 0)
        return 0;

    memset(carte, 0, sizeof(*carte));
    carte->largeur = largeur;
    carte->hauteur = hauteur;
    carte->niveau_min_zone = niveau_min;

    for (int y = 0; y < hauteur; y++) {
        for (int x = 0; x < largeur; x++) {
            int bord = x == 0 || y == 0 || x == largeur - 1 || y == hauteur - 1;
            carte->grille[y][x] = bord ? '#' : '.';
        }
    }
    return 1;
}

int editeur_placer(Carte *carte, int x, int y, char bloc) {
    if (carte == NULL || carte->largeur < 1 || carte->largeur > CARTE_LARGEUR_MAX
        || carte->hauteur < 1 || carte->hauteur > CARTE_HAUTEUR_MAX
        || x < 0 || y < 0 || x >= carte->largeur || y >= carte->hauteur)
        return 0;
    if (bloc == '\0' || strchr("#.HDZ", bloc) == NULL)
        return 0;

    carte->grille[y][x] = bloc;
    return 1;
}

int editeur_sauvegarder(const Carte *carte, const char *chemin) {
    if (carte == NULL || chemin == NULL || carte->largeur < 1
        || carte->largeur > CARTE_LARGEUR_MAX || carte->hauteur < 1
        || carte->hauteur > CARTE_HAUTEUR_MAX)
        return 0;

    FILE *f = fopen(chemin, "w");
    if (f == NULL)
        return 0;

    int ok = fprintf(f, "%d %d %d\n", carte->largeur, carte->hauteur,
                     carte->niveau_min_zone) >= 0;
    for (int y = 0; y < carte->hauteur && ok; y++)
        ok = fprintf(f, "%s\n", carte->grille[y]) >= 0;

    if (fclose(f) != 0)
        ok = 0;
    return ok;
}
