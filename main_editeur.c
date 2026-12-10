#include <stdio.h>
#include "editeur.h"

int main(int argc, char *argv[]) {
    Carte carte;
    char ligne[64];
    char commande, autre;
    int x, y;
    char bloc;

    if (argc != 2) {
        printf("Usage : %s fichier.txt\n", argv[0]);
        return 1;
    }

    if (!carte_charger(&carte, argv[1])) {
        FILE *f = fopen(argv[1], "r");
        if (f != NULL) {
            fclose(f);
            printf("Fichier de carte invalide.\n");
            return 1;
        }
        if (!editeur_nouvelle(&carte, 12, 7, 5))
            return 1;
    }

    while (1) {
        printf("\n");
        carte_afficher(&carte, -1, -1);
        printf("p x y bloc : poser (# . H D Z), x et y partent de 0\n");
        printf("s : sauvegarder    q : quitter\n> ");

        if (fgets(ligne, sizeof(ligne), stdin) == NULL)
            break;
        int nb_champs = sscanf(ligne, " %c %c", &commande, &autre);
        if (nb_champs == 1 && commande == 'q')
            break;
        if (nb_champs == 1 && commande == 's') {
            printf(editeur_sauvegarder(&carte, argv[1])
                   ? "Sauvegarde OK\n" : "Erreur de sauvegarde\n");
        } else if (sscanf(ligne, "p %d %d %c", &x, &y, &bloc) != 3
                   || !editeur_placer(&carte, x, y, bloc)) {
            printf("Commande invalide\n");
        }
    }
    return 0;
}
