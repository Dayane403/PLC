#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "carte.h"
#include "combat_manager.h"
#include "progression.h"
#include "plugin_loader.h"

#define NB_MODELES_MAX 20
#define NB_STARTERS 3
#define CHEMIN_CARTE "carte1.txt"
#define CHEMIN_LISTE_PLUGINS "plugins/liste.txt"
#define DEPART_X 1
#define DEPART_Y 1
#define NIVEAU_DEPART 3
#define CHANCE_RENCONTRE 30
#define NB_CREATURES_DRESSEUR 2

static int ChargerModeles(Creature modeles[]) {
    int nb = 0;

    creer_flamby(&modeles[nb++]);
    creer_aquali(&modeles[nb++]);
    creer_feuillu(&modeles[nb++]);
    nb += charger_liste_plugins(CHEMIN_LISTE_PLUGINS, modeles + nb, NB_MODELES_MAX - nb);
    return nb;
}

static void ViderLigne(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

static void FinDeSaisie(void) {
    printf("\nFin de la saisie.\n");
    exit(EXIT_FAILURE);
}

char LireCommande(void) {
    int c;

    printf("> ");
    do {
        c = getchar();
    } while (c == ' ' || c == '\t');
    if (c == EOF)
        FinDeSaisie();
    if (c != '\n')
        ViderLigne();
    return (char)tolower(c);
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

static void VerifierCapacites(void) {
    if (trouver_capacite("Charge") == NULL) {
        Capacite charge = {
            .nom = "Charge",
            .description = "Fonce sur l'adversaire.",
            .type = TYPE_NORMAL,
            .puissance = 5,
            .effet = NULL
        };
        printf("Plugin de Charge absent : Charge par defaut.\n");
        enregistrer_capacite(&charge);
    }
}

static void LireNom(char nom[], int taille) {
    printf("Ton nom : ");
    if (fgets(nom, taille, stdin) == NULL) {
        printf("\nFin de la saisie.\n");
        exit(EXIT_FAILURE);
    }
    if (strchr(nom, '\n') == NULL) {
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
            ;
    }
    nom[strcspn(nom, "\n")] = '\0';
    if (nom[0] == '\0')
        snprintf(nom, taille, "%s", "Sacha");
}

static void ChoisirStarter(Perso * joueur, const Creature modeles[]) {
    Creature starter;

    printf("\nChoisis ta premiere creature :\n");
    for (int i = 0; i < NB_STARTERS; i++)
        printf("  %d. %s (%s)\n", i + 1, modeles[i].nom, nom_du_type(modeles[i].type));
    int choix = LireEntier(1, NB_STARTERS) - 1;

    creer_creature_sauvage(&starter, &modeles[choix], 1, NIVEAU_DEPART);
    AddCreatureToTeam(joueur, &starter);
}

static int NiveauSauvage(const Perso * joueur) {
    int niveau = perso_niveau_max(joueur) - 1 - rand() % 2;
    if (niveau < 1)
        niveau = 1;
    return niveau;
}

static int CombatSauvage(Perso * joueur, const Creature modeles[], int nb_modeles) {
    Creature sauvage;
    Combat combat;

    creer_creature_sauvage(&sauvage, modeles, nb_modeles, NiveauSauvage(joueur));
    printf("\nUn %s sauvage de niveau %d apparait !\n", sauvage.nom, sauvage.niveau);
    afficher_dessin_combat(&sauvage);

    if (!CreerCombat(&combat, joueur, NULL, &sauvage, COMBAT_SAUVAGE))
        return CAMP_ADVERSAIRE;
    return CombatJoueur(&combat);
}

static int CombatContreDresseur(Perso * joueur, const Creature modeles[], int nb_modeles) {
    Perso dresseur;
    Combat combat;

    CreerPerso(&dresseur, "Le dresseur");
    for (int i = 0; i < NB_CREATURES_DRESSEUR; i++) {
        creer_creature_sauvage(&dresseur.equipe_creature[i], modeles, nb_modeles,
                               perso_niveau_max(joueur));
        dresseur.nb_creature_equipe++;
    }

    printf("\nUn dresseur te defie avec %d creatures !\n", NB_CREATURES_DRESSEUR);
    afficher_dessin_combat(&dresseur.equipe_creature[0]);

    if (!CreerCombat(&combat, joueur, &dresseur, NULL, COMBAT_DRESSEUR))
        return CAMP_ADVERSAIRE;
    return CombatJoueur(&combat);
}

static void AfficherAide(int niveau_zone) {
    printf("\nCommandes : z q s d pour se deplacer, e equipe, c se soigner (au depart),\n");
    printf("            h aide, x quitter\n");
    printf("Carte : @ toi, # mur, H hautes herbes, D dresseur,\n");
    printf("        Z zone reservee aux creatures de niveau %d.\n", niveau_zone);
}

int main(void) {
    Creature modeles[NB_MODELES_MAX];
    Perso joueur;
    Carte carte;
    char nom[TAILLE_NOM_PERSO];
    int x = DEPART_X;
    int y = DEPART_Y;
    int jouer = 1;

    srand(time(NULL));
    printf("===== Dresseur de creatures =====\n");

    int nb_modeles = ChargerModeles(modeles);
    VerifierCapacites();
    if (!carte_charger(&carte, CHEMIN_CARTE)) {
        printf("Impossible de charger %s.\n", CHEMIN_CARTE);
        decharger_plugins();
        return 1;
    }

    LireNom(nom, TAILLE_NOM_PERSO);
    CreerPerso(&joueur, nom);
    ChoisirStarter(&joueur, modeles);
    AfficherAide(carte.niveau_min_zone);

    while (jouer) {
        int resultat = CAMP_JOUEUR;

        printf("\n");
        carte_afficher(&carte, x, y);

        char commande = LireCommande();
        switch (commande) {
        case 'x':
            jouer = 0;
            break;
        case 'h':
            AfficherAide(carte.niveau_min_zone);
            break;
        case 'e':
            AfficherPerso(&joueur);
            break;
        case 'c':
            if (x == DEPART_X && y == DEPART_Y) {
                SoignerEquipe(&joueur);
                printf("Ton equipe est soignee.\n");
            }
            else
                printf("On ne peut se soigner qu'au point de depart.\n");
            break;
        case 'z':
        case 'q':
        case 's':
        case 'd':
            switch (carte_deplacer(&carte, &joueur, &x, &y, commande)) {
            case MOVE_OK:
                break;
            case MOVE_BLOQUE:
                printf("Un mur bloque le passage.\n");
                break;
            case MOVE_NIVEAU_INSUFFISANT:
                printf("Il faut une creature de niveau %d pour entrer ici.\n", carte.niveau_min_zone);
                break;
            case MOVE_COMBAT_SAUVAGE:
                if (rand() % 100 < CHANCE_RENCONTRE)
                    resultat = CombatSauvage(&joueur, modeles, nb_modeles);
                break;
            case MOVE_COMBAT_DRESSEUR:
                resultat = CombatContreDresseur(&joueur, modeles, nb_modeles);
                if (resultat == CAMP_JOUEUR) {
                    carte.grille[y][x] = '.';
                    printf("Le dresseur s'en va.\n");
                }
                break;
            }
            break;
        default:
            printf("Commande inconnue (h pour l'aide).\n");
            break;
        }

        if (resultat == CAMP_ADVERSAIRE) {
            printf("Tu retournes au point de depart et ton equipe est soignee.\n");
            SoignerEquipe(&joueur);
            x = DEPART_X;
            y = DEPART_Y;
        }
    }

    decharger_plugins();
    printf("A bientot %s !\n", joueur.nom);
    return 0;
}
