# PROJET LANGAGE C : Dresseur de créatures (Pokémon moddable)

Petit jeu en C, en console, où l'on se déplace sur une carte, rencontre des créatures
sauvages, combat des dresseurs, recrute des créatures et les fait monter de niveau.
Le jeu est **moddable** : des créatures et des capacités peuvent être ajoutées sans
recompiler le jeu, sous forme de plugins (`.dll` sous Windows, `.so` sous Linux).

## Organisation du code

| Fichier(s) | Rôle |
<<<<<<< HEAD
| --- | --- |
=======
|---|---|
>>>>>>> 682cabf1933a0522e03f12d3bec425113fab6309
| `creature.c/.h` | Structure `Creature`, types (Feu, Eau, Plante, Electrique, Normal), table d'efficacité, apprentissage de capacités par niveau, créatures codées en dur (Flamby, Aquali, Feuillu) |
| `perso.c/.h` | Personnage : équipe (8 max) et stockage (100 max) |
| `capacite.c/.h` | Catalogue des capacités (enregistrement, recherche par nom) |
| `combat_manager.c/.h` | Combats sauvages et de dresseur : attaque, changement, fuite, recrutement, combat manuel et automatique |
| `progression.c/.h` | XP, montée de niveau, soin de l'équipe |
| `carte.c/.h` | Chargement, affichage et déplacement sur la carte |
| `editeur.c/.h`, `main_editeur.c` | Éditeur de cartes en console |
| `plugin_loader.c/.h` | Chargement dynamique des plugins (`LoadLibrary` / `dlopen`) |
| `plugins/` | Plugins (`voltix_plugin.c`) et `liste.txt` (liste des plugins à charger) |
<<<<<<< HEAD
| `jeu.c` | Programme principal |
=======
| `jeu.c` | Programme principal (version console) |
| `gui.c` | Version graphique du jeu (bibliothèque raylib) |
>>>>>>> 682cabf1933a0522e03f12d3bec425113fab6309
| `test_*.c`, `main_test.c` | Tests |

## Compilation (Windows, GCC / MSYS2)

Jeu :

```text
gcc -std=c99 -Wall -Wextra -o jeu.exe jeu.c carte.c combat_manager.c creature.c perso.c progression.c plugin_loader.c capacite.c
```

Plugin Voltix (créature) :

```text
gcc -std=c99 -Wall -Wextra -shared -o plugins/voltix.dll plugins/voltix_plugin.c
```

Sous Linux : ajouter `-ldl` à la compilation du jeu, et `-fPIC -o plugins/voltix.so` pour le plugin.

Lancement (la carte par défaut est `carte1.txt`, on peut en passer une autre en argument) :

```text
jeu.exe
jeu.exe ma_carte.txt
```

<<<<<<< HEAD
## Jouer
=======
## Version graphique (raylib)

`gui.c` est une interface graphique du même jeu : mêmes règles, même moteur
(`combat_manager.c`, `creature.c`, `carte.c`, plugins...), seul l'affichage change.
Elle nécessite la bibliothèque gratuite [raylib](https://www.raylib.com).

Installation sous Windows avec MSYS2 (terminal **MSYS2 UCRT64**) :

```text
pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-raylib
```

Compilation (toujours dans le terminal UCRT64, depuis le dossier du projet) :

```text
gcc -std=c99 -Wall -Wextra -o gui.exe gui.c carte.c combat_manager.c creature.c perso.c progression.c plugin_loader.c capacite.c -lraylib -lopengl32 -lgdi32 -lwinmm
./gui.exe
```

Contrôles : flèches ou ZQSD pour se déplacer, `C` pour soigner l'équipe au point de départ,
Échap pour quitter. Les combats se jouent à la souris (Attaquer, Equipe, Fuir, Recruter).
La version console (`jeu.c`) reste disponible et ne nécessite pas raylib.

## Jouer (version console)
>>>>>>> 682cabf1933a0522e03f12d3bec425113fab6309

Commandes sur la carte : `z q s d` déplacement, `e` voir l'équipe, `c` soigner l'équipe
(uniquement au point de départ), `h` aide, `x` quitter.

Légende : `@` joueur, `#` mur, `.` sol, `H` hautes herbes (rencontre sauvage possible),
`D` dresseur, `Z` zone réservée aux joueurs ayant une créature du niveau minimum indiqué
dans le fichier de carte.

En combat : attaquer, changer de créature, fuir (impossible contre un dresseur) ou recruter
(possible seulement contre une créature sauvage ; plus ses PV sont bas, plus la chance est
élevée, 10 % minimum). Une créature recrutée va dans l'équipe, ou au stockage si l'équipe est pleine.
Si toute l'équipe est KO, le joueur retourne au départ et l'équipe est soignée.

## Format d'une carte

```text
largeur hauteur niveau_min_zone
<hauteur lignes de <largeur> caractères parmi # . H D Z>
```

## Éditeur de carte

```text
gcc -std=c99 -Wall -Wextra -o editeur.exe main_editeur.c editeur.c carte.c
editeur.exe ma_carte.txt
```

La carte est créée si le fichier n'existe pas. `p x y bloc` place un mur (`#`), du sol (`.`),
de l'herbe (`H`), un dresseur (`D`) ou une zone (`Z`). `s` sauvegarde, `q` quitte.

## Système de plugins

Le fichier `plugins/liste.txt` contient une ligne par plugin :

```text
creature voltix
capacite charge
```

`creature nom` charge `plugins/nom.dll` et appelle sa fonction `charger_creature(Creature *)`,
qui remplit le modèle de la créature. `capacite nom` appelle `charger_capacite(Capacite *)`
et enregistre la capacité dans le catalogue. Les modèles chargés s'ajoutent à Flamby, Aquali
et Feuillu pour les rencontres sauvages et les dresseurs.

Pour créer sa propre créature : copier `plugins/voltix_plugin.c`, changer les statistiques,
le dessin et les apprentissages, compiler en `.dll`, puis ajouter la ligne dans `liste.txt`.

## Tests

```text
gcc -std=c99 -Wall -Wextra -o test_carte.exe test_carte.c carte.c creature.c perso.c
gcc -std=c99 -Wall -Wextra -o test_progression.exe test_progression.c progression.c creature.c perso.c
gcc -std=c99 -Wall -Wextra -o test_capacite.exe test_capacite.c capacite.c creature.c
gcc -std=c99 -Wall -Wextra -o test_combat_auto.exe test_combat_auto.c combat_manager.c bouchon_capacite.c progression.c creature.c perso.c
```

Chaque exécutable affiche « Tous les tests ... passent » si tout est bon.
`test_combat_auto` utilise `bouchon_capacite.c` (un faux catalogue) à la place de `capacite.c`.
`test_combat_joueur.c` permet de jouer un combat à la main, et `main_test.c` de tester les
créatures et le plugin Voltix.

## Équipe

Projet réalisé en groupe dans le cadre du cours de Langage C (ESGI).
