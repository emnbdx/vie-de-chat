# Vie de Chat

Jeu Game Boy Color où l'on s'occupe d'un chat à deux : on incarne tour à tour le chat et sa maîtresse. Cinq jauges indiquent ce dont il a besoin (faim, soif, câlins, litière, sommeil), et son comportement prévient quand il ne veut pas de câlin. Une journée dure 5 minutes.

Remplir une gamelle ou nettoyer la litière déclenche un petit calcul (additions, soustractions, lecture de l'heure). Chaque fin de journée se termine par un bilan et une question vrai/faux du vétérinaire. Le record est conservé dans la SRAM de la cartouche.

## Commandes

| Touche | Effet |
| --- | --- |
| Croix | Se déplacer |
| A | Action du lieu (manger, boire, sieste, litière, câlin, remplir, nettoyer, essuyer) |
| B | Miaou (chat) ou appeler le chat (fille) |
| SELECT | Changer de personnage |
| START | Pause |

Dans un défi : gauche et droite pour choisir, A pour valider puis continuer.

En pause : START ou A pour reprendre, B pour revenir au titre.

## Compiler

```sh
make
```

`make` appelle `build.sh`, et `make clean` supprime les fichiers produits. Au premier lancement, le script télécharge [GBDK-2020](https://github.com/gbdk-2020/gbdk-2020/releases) 4.6.0 (macOS arm64 ou Intel, Linux arm64 ou x64) dans `tools/gbdk`. Ce dossier est ignoré par git. Les fois suivantes, il réutilise cette copie. `GBDK_HOME` force un autre emplacement s'il est défini.

Cela produit `viedechat.gbc` (cartouche GBC, MBC5 avec RAM et pile, nom interne `VIEDECHAT`). Le fichier se lance dans un émulateur Game Boy Color (SameBoy, mGBA, BGB…).

## Régénérer les graphismes

`gfx.c` et `gfx.h` sont produits par `gen.py` : tuiles du décor, sprites du chat et de la fille, police, textes et questions. Le script a besoin de Python 3, de [Pillow](https://python-pillow.org/), de NumPy, et d'une police TrueType.

```sh
make gfx FONT=/chemin/vers/police.ttf
```

Il écrit `gfx.c` et `gfx.h` dans le dossier indiqué, plus deux aperçus : `prev_room.png` (la pièce) et `prev_sprites.png` (les poses).

## Fichiers

| Fichier | Rôle |
| --- | --- |
| `main.c` | Jeu : déplacements, besoins, défis, bilan, son, sauvegarde du record |
| `gen.py` | Génération des tuiles, sprites, cartes et textes |
| `gfx.c`, `gfx.h` | Données graphiques générées |
| `build.sh` | Compilation avec `lcc` |
| `Makefile` | Raccourcis `make`, `make gfx`, `make clean` |
