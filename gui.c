#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "raylib.h"
#include "carte.h"
#include "combat_manager.h"
#include "progression.h"
#include "plugin_loader.h"

/* Definie dans combat_manager.c mais sans prototype dans le .h */
void RemplacerAuto(Combat *combat, Camp camp);

#define LARGEUR_FENETRE 720
#define HAUTEUR_FENETRE 480
#define NB_MODELES_MAX 20
#define CHEMIN_CARTE "carte1.txt"
#define CHEMIN_LISTE_PLUGINS "plugins/liste.txt"
#define DEPART_X 1
#define DEPART_Y 1
#define NIVEAU_DEPART 3
#define CHANCE_RENCONTRE 30
#define NB_CREATURES_DRESSEUR 2

typedef enum
{
    ECRAN_CARTE,
    ECRAN_COMBAT
} Ecran;
typedef enum
{
    MENU_PRINCIPAL,
    MENU_ATTAQUE,
    MENU_EQUIPE,
    MENU_FORCE,
    MENU_FIN
} MenuCombat;

static Creature modeles[NB_MODELES_MAX];
static int nb_modeles = 0;
static Perso joueur, dresseur;
static Creature sauvage;
static Combat combat;
static Carte carte;
static int px = DEPART_X, py = DEPART_Y;

static Ecran ecran = ECRAN_CARTE;
static MenuCombat menu = MENU_PRINCIPAL;
static int resultat_combat = CAMP_JOUEUR;
static char log1[160], log2[160], texte_fin[160];
static char message[160] = "Fleches ou ZQSD pour bouger, C pour se soigner au depart";

/* ---------- Initialisation (comme jeu.c) ---------- */

static void ChargerModeles(void)
{
    creer_flamby(&modeles[nb_modeles++]);
    creer_aquali(&modeles[nb_modeles++]);
    creer_feuillu(&modeles[nb_modeles++]);
    nb_modeles += charger_liste_plugins(CHEMIN_LISTE_PLUGINS, modeles + nb_modeles,
                                        NB_MODELES_MAX - nb_modeles);
}

static void VerifierCapacites(void)
{
    if (trouver_capacite("Charge") == NULL)
    {
        Capacite charge = {
            .nom = "Charge",
            .description = "Fonce sur l'adversaire.",
            .type = TYPE_NORMAL,
            .puissance = 5,
            .effet = NULL};
        enregistrer_capacite(&charge);
    }
}

/* ---------- Boutons et dessins ---------- */

static int Bouton(Rectangle r, const char *texte, int actif)
{
    Vector2 souris = GetMousePosition();
    int survol = actif && CheckCollisionPointRec(souris, r);
    Color fond = !actif ? GRAY : (survol ? SKYBLUE : LIGHTGRAY);
    DrawRectangleRec(r, fond);
    DrawRectangleLines((int)r.x, (int)r.y, (int)r.width, (int)r.height, BLACK);
    DrawText(texte, (int)r.x + 10, (int)(r.y + r.height / 2) - 10, 20, BLACK);
    return survol && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static Rectangle CaseBouton(int i, int n)
{
    float w = (680.0f - (n - 1) * 10) / n;
    Rectangle r = {20 + i * (w + 10), 340, w, 56};
    return r;
}

static Rectangle CaseEquipe(int i)
{
    Rectangle r = {20 + (i % 2) * 345, 270 + (i / 2) * 40, 335, 34};
    return r;
}

static Color CouleurType(TypeCreature type)
{
    switch (type)
    {
    case TYPE_FEU:
        return RED;
    case TYPE_EAU:
        return BLUE;
    case TYPE_PLANTE:
        return GREEN;
    case TYPE_ELECTRIQUE:
        return GOLD;
    default:
        return GRAY;
    }
}

static void DessinerSprite(const Creature *c, int x, int y)
{
    char s[2] = {c->symbole, '\0'};
    DrawCircle(x, y, 40, CouleurType(c->type));
    DrawText(s, x - 8, y - 16, 32, WHITE);
}

static void BarrePV(const Creature *c, int x, int y, int largeur)
{
    float ratio = c->pv_max > 0 ? (float)c->pv / c->pv_max : 0.0f;
    Color couleur = ratio > 0.5f ? GREEN : (ratio > 0.2f ? ORANGE : RED);
    DrawRectangle(x, y, largeur, 14, DARKGRAY);
    DrawRectangle(x, y, (int)(largeur * ratio), 14, couleur);
    DrawRectangleLines(x, y, largeur, 14, BLACK);
}

static void PanneauCreature(const Creature *c, const char *prefixe, int x, int y)
{
    char texte[120];
    snprintf(texte, sizeof(texte), "%s%s  N.%d (%s)", prefixe, c->nom, c->niveau,
             nom_du_type(c->type));
    DrawText(texte, x, y, 20, BLACK);
    BarrePV(c, x, y + 28, 240);
    snprintf(texte, sizeof(texte), "%d/%d PV", c->pv, c->pv_max);
    DrawText(texte, x, y + 46, 18, DARKGRAY);
}

/* ---------- Logique du combat (reutilise combat_manager.c) ---------- */

static void Terminer(int resultat, const char *texte)
{
    resultat_combat = resultat;
    snprintf(texte_fin, sizeof(texte_fin), "%s", texte);
    menu = MENU_FIN;
}

static void TourAdversaire(void)
{
    Creature *adv = combat.current_creature_joueur2;
    Creature *moi = combat.current_creature_joueur1;
    int pv_avant = moi->pv;

    if (CreatureAttaque(&combat, CAMP_ADVERSAIRE, ChoixAdversaire(adv)))
        snprintf(log2, sizeof(log2), "%s attaque : -%d PV pour %s", adv->nom,
                 pv_avant - moi->pv, moi->nom);
    else
        snprintf(log2, sizeof(log2), "%s rate son attaque.", adv->nom);
}

/* A appeler apres une action du joueur qui consomme le tour */
static void ApresAction(void)
{
    combat.nb_round++;

    if (EstKO(combat.current_creature_joueur2))
    {
        Creature *gagnant = combat.current_creature_joueur1;
        int xp = XpGagnee(combat.current_creature_joueur2);
        int niveau_avant = gagnant->niveau;
        char ko[80];

        snprintf(ko, sizeof(ko), "%s est KO !", combat.current_creature_joueur2->nom);
        GagnerXP(gagnant, xp);
        if (gagnant->niveau > niveau_avant)
            snprintf(log2, sizeof(log2), "%s +%d XP. %s passe niveau %d !", ko, xp,
                     gagnant->nom, gagnant->niveau);
        else
            snprintf(log2, sizeof(log2), "%s +%d XP.", ko, xp);

        RemplacerAuto(&combat, CAMP_ADVERSAIRE);
        if (EstKO(combat.current_creature_joueur2))
            Terminer(CAMP_JOUEUR, "Tu as gagne le combat !");
        return;
    }

    TourAdversaire();
    if (EstKO(combat.current_creature_joueur1))
    {
        if (NbCreaturesDebout(combat.joueur1) > 0)
            menu = MENU_FORCE;
        else
            Terminer(CAMP_ADVERSAIRE, "Toute ton equipe est KO, tu as perdu...");
    }
}

static void ActionAttaque(int numero)
{
    Creature *moi = combat.current_creature_joueur1;
    Creature *adv = combat.current_creature_joueur2;
    int pv_avant = adv->pv;

    log2[0] = '\0';
    if (CreatureAttaque(&combat, CAMP_JOUEUR, numero))
    {
        snprintf(log1, sizeof(log1), "%s utilise %s : -%d PV", moi->nom,
                 moi->capacites[numero], pv_avant - adv->pv);
        ApresAction();
    }
    else
    {
        snprintf(log1, sizeof(log1), "Capacite indisponible (plugin manquant ?).");
    }
}

static void ActionFuite(void)
{
    if (LeaveFight(&combat))
        Terminer(RESULTAT_FUITE, "Tu prends la fuite !");
    else
        snprintf(log1, sizeof(log1), "Impossible de fuir un combat de dresseur !");
}

static void ActionRecrutement(void)
{
    char nom[TAILLE_NOM];
    int r;

    snprintf(nom, sizeof(nom), "%s", combat.current_creature_joueur2->nom);
    log2[0] = '\0';
    r = CreatureRecruit(&combat);
    if (r == -1)
    {
        snprintf(log1, sizeof(log1), "Recrutement impossible.");
    }
    else if (r == 1)
    {
        snprintf(log1, sizeof(log1), "%s accepte de te suivre !", nom);
        Terminer(RESULTAT_RECRUE, "Nouvelle creature recrutee !");
    }
    else
    {
        snprintf(log1, sizeof(log1), "%s refuse de te suivre !", nom);
        ApresAction();
    }
}

static void InitEcranCombat(const char *intro)
{
    ecran = ECRAN_COMBAT;
    menu = MENU_PRINCIPAL;
    snprintf(log1, sizeof(log1), "%s", intro);
    log2[0] = '\0';
}

/* Retour au depart apres une defaite */
static void Defaite(void)
{
    SoignerEquipe(&joueur);
    px = DEPART_X;
    py = DEPART_Y;
    snprintf(message, sizeof(message), "Tu retournes au point de depart, equipe soignee.");
}

static void DemarrerSauvage(void)
{
    char intro[160];
    int niveau = perso_niveau_max(&joueur) - 1 - rand() % 2;

    if (niveau < 1)
        niveau = 1;
    creer_creature_sauvage(&sauvage, modeles, nb_modeles, niveau);
    if (!CreerCombat(&combat, &joueur, NULL, &sauvage, COMBAT_SAUVAGE))
    {
        Defaite();
        return;
    }
    snprintf(intro, sizeof(intro), "Un %s sauvage de niveau %d apparait !", sauvage.nom,
             sauvage.niveau);
    InitEcranCombat(intro);
}

static void DemarrerDresseur(void)
{
    int i;

    CreerPerso(&dresseur, "Le dresseur");
    for (i = 0; i < NB_CREATURES_DRESSEUR; i++)
    {
        creer_creature_sauvage(&dresseur.equipe_creature[i], modeles, nb_modeles,
                               perso_niveau_max(&joueur));
        dresseur.nb_creature_equipe++;
    }
    if (!CreerCombat(&combat, &joueur, &dresseur, NULL, COMBAT_DRESSEUR))
    {
        Defaite();
        return;
    }
    InitEcranCombat("Un dresseur te defie !");
}

static void FinCombat(void)
{
    ecran = ECRAN_CARTE;
    if (resultat_combat == CAMP_ADVERSAIRE)
    {
        Defaite();
    }
    else if (resultat_combat == CAMP_JOUEUR && combat.type == COMBAT_DRESSEUR)
    {
        carte.grille[py][px] = '.';
        snprintf(message, sizeof(message), "Le dresseur s'en va.");
    }
    else
    {
        snprintf(message, sizeof(message), "Fleches ou ZQSD pour bouger.");
    }
}

/* ---------- Ecran de combat ---------- */

static void DessinerCombat(void)
{
    const Creature *moi = combat.current_creature_joueur1;
    const Creature *adv = combat.current_creature_joueur2;
    char texte[120];
    int choix = -1;
    int i;

    ClearBackground(RAYWHITE);
    PanneauCreature(adv, combat.type == COMBAT_SAUVAGE ? "Sauvage : " : "Adversaire : ", 40, 20);
    DessinerSprite(adv, 620, 70);
    PanneauCreature(moi, "Toi : ", 420, 140);
    DessinerSprite(moi, 100, 170);

    switch (menu)
    {
    case MENU_PRINCIPAL:
    {
        int sauvage_ok = (combat.type == COMBAT_SAUVAGE);
        DrawText(log1, 20, 250, 20, BLACK);
        DrawText(log2, 20, 275, 20, DARKGRAY);
        snprintf(texte, sizeof(texte), "Recruter (%d%%)", sauvage_ok ? ChanceRecrutement(adv) : 0);
        if (Bouton(CaseBouton(0, 4), "Attaquer", 1))
            choix = 0;
        if (Bouton(CaseBouton(1, 4), "Equipe", 1))
            choix = 1;
        if (Bouton(CaseBouton(2, 4), "Fuir", sauvage_ok))
            choix = 2;
        if (Bouton(CaseBouton(3, 4), sauvage_ok ? texte : "Recruter", sauvage_ok))
            choix = 3;
        if (choix == 0)
            menu = MENU_ATTAQUE;
        else if (choix == 1)
            menu = MENU_EQUIPE;
        else if (choix == 2)
            ActionFuite();
        else if (choix == 3)
            ActionRecrutement();
        break;
    }
    case MENU_ATTAQUE:
    {
        int n = moi->nb_capacites;
        DrawText("Choisis une capacite :", 20, 250, 20, BLACK);
        for (i = 0; i < n; i++)
            if (Bouton(CaseBouton(i, n + 1), moi->capacites[i], 1))
                choix = i;
        if (Bouton(CaseBouton(n, n + 1), "Retour", 1))
            choix = n;
        if (choix == n)
            menu = MENU_PRINCIPAL;
        else if (choix >= 0)
        {
            menu = MENU_PRINCIPAL;
            ActionAttaque(choix);
        }
        break;
    }
    case MENU_EQUIPE:
    case MENU_FORCE:
    {
        int n = combat.joueur1->nb_creature_equipe;
        DrawText(menu == MENU_FORCE ? "Ta creature est KO ! Choisis la suivante :"
                                    : "Choisis une creature :",
                 20, 235, 20, BLACK);
        for (i = 0; i < n; i++)
        {
            const Creature *c = &combat.joueur1->equipe_creature[i];
            int dispo = !EstKO(c) && c != moi;
            snprintf(texte, sizeof(texte), "%d. %s N.%d %d/%d PV%s", i + 1, c->nom, c->niveau,
                     c->pv, c->pv_max, EstKO(c) ? " KO" : (c == moi ? " (en combat)" : ""));
            if (Bouton(CaseEquipe(i), texte, dispo))
                choix = i;
        }
        if (menu == MENU_EQUIPE && Bouton(CaseEquipe(n), "Retour", 1))
            choix = n;
        if (menu == MENU_EQUIPE && choix == n)
        {
            menu = MENU_PRINCIPAL;
        }
        else if (choix >= 0 && choix < n)
        {
            int force = (menu == MENU_FORCE);
            if (CreatureSwitch(&combat, CAMP_JOUEUR, choix))
            {
                menu = MENU_PRINCIPAL;
                snprintf(log1, sizeof(log1), "Tu envoies %s !",
                         combat.current_creature_joueur1->nom);
                log2[0] = '\0';
                if (!force)
                    ApresAction();
            }
        }
        break;
    }
    case MENU_FIN:
    {
        Rectangle continuer = {260, 340, 200, 56};
        DrawText(log1, 20, 250, 20, BLACK);
        DrawText(log2, 20, 275, 20, DARKGRAY);
        DrawText(texte_fin, 20, 300, 24, DARKBLUE);
        if (Bouton(continuer, "Continuer", 1) || IsKeyPressed(KEY_ENTER))
            FinCombat();
        break;
    }
    }
}

/* ---------- Ecran de la carte ---------- */

static Color CouleurCase(char bloc)
{
    switch (bloc)
    {
    case '#':
        return DARKGRAY;
    case 'H':
        return GREEN;
    case 'D':
        return RED;
    case 'Z':
        return PURPLE;
    default:
        return LIGHTGRAY;
    }
}

static void DessinerCarte(int taille)
{
    char texte[160];
    int bas = carte.hauteur * taille + 10;
    int i, j;

    ClearBackground(BLACK);
    for (j = 0; j < carte.hauteur; j++)
        for (i = 0; i < carte.largeur; i++)
            DrawRectangle(i * taille, j * taille, taille - 1, taille - 1,
                          CouleurCase(carte.grille[j][i]));
    DrawCircle(px * taille + taille / 2, py * taille + taille / 2, taille / 3, BLUE);

    DrawText(message, 10, bas, 20, WHITE);
    snprintf(texte, sizeof(texte), "Equipe : %d creature(s), meilleur niveau %d",
             joueur.nb_creature_equipe, perso_niveau_max(&joueur));
    DrawText(texte, 10, bas + 28, 18, LIGHTGRAY);
}

static void GererDeplacement(void)
{
    char dir = 0;

    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))
        dir = 'z';
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S))
        dir = 's';
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))
        dir = 'q';
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
        dir = 'd';

    if (IsKeyPressed(KEY_C))
    {
        if (px == DEPART_X && py == DEPART_Y)
        {
            SoignerEquipe(&joueur);
            snprintf(message, sizeof(message), "Ton equipe est soignee.");
        }
        else
        {
            snprintf(message, sizeof(message), "On ne peut se soigner qu'au point de depart.");
        }
    }
    if (dir == 0)
        return;

    switch (carte_deplacer(&carte, &joueur, &px, &py, dir))
    {
    case MOVE_OK:
        message[0] = '\0';
        break;
    case MOVE_BLOQUE:
        snprintf(message, sizeof(message), "Un mur bloque le passage.");
        break;
    case MOVE_NIVEAU_INSUFFISANT:
        snprintf(message, sizeof(message), "Il faut une creature de niveau %d pour entrer ici.",
                 carte.niveau_min_zone);
        break;
    case MOVE_COMBAT_SAUVAGE:
        message[0] = '\0';
        if (rand() % 100 < CHANCE_RENCONTRE)
            DemarrerSauvage();
        break;
    case MOVE_COMBAT_DRESSEUR:
        message[0] = '\0';
        DemarrerDresseur();
        break;
    }
}

int main(int argc, char *argv[])
{
    const char *chemin_carte = (argc > 1) ? argv[1] : CHEMIN_CARTE;
    Creature starter;
    int taille;

    srand((unsigned)time(NULL));
    ChargerModeles();
    VerifierCapacites();
    if (!carte_charger(&carte, chemin_carte))
    {
        printf("Impossible de charger %s.\n", chemin_carte);
        decharger_plugins();
        return 1;
    }

    CreerPerso(&joueur, "Joueur");
    creer_creature_sauvage(&starter, &modeles[0], 1, NIVEAU_DEPART);
    AddCreatureToTeam(&joueur, &starter);

    taille = LARGEUR_FENETRE / carte.largeur;
    if (400 / carte.hauteur < taille)
        taille = 400 / carte.hauteur;
    if (taille > 48)
        taille = 48;

    InitWindow(LARGEUR_FENETRE, HAUTEUR_FENETRE, "Dresseur de creatures");
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        if (ecran == ECRAN_CARTE)
            GererDeplacement();

        BeginDrawing();
        if (ecran == ECRAN_CARTE)
            DessinerCarte(taille);
        else
            DessinerCombat();
        EndDrawing();
    }

    CloseWindow();
    decharger_plugins();
    return 0;
}