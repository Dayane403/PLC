# PROJET LANGAGE C

## Editeur de carte

Compilation sous Windows avec GCC :

```text
gcc -std=c99 -Wall -Wextra -o editeur.exe main_editeur.c editeur.c carte.c
```

Lancement :

```text
editeur.exe ma_carte.txt
```

La carte est creee si le fichier n'existe pas. `p x y bloc` place un mur (`#`), du sol (`.`), de l'herbe (`H`), un dresseur (`D`) ou une zone (`Z`). `s` sauvegarde la carte au format lu par le jeu, et `q` quitte.
