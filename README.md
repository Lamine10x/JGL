# JGL - Java Games Launcher (Old 3DS)

Lance des jeux Java de téléphone (J2ME / MIDP 2.0, fichiers `.jar`) sur Nintendo 3DS.

**Projet open source**, sous licence MIT (voir `LICENSE`) : chacun peut utiliser, modifier et partager le code librement. Les contributions sont les bienvenues.

Aucun jeu n'est fourni : utilisez uniquement des jeux que vous possédez.

## Installer
1. Copier `dist/JGL.cia` sur la carte SD et l'installer avec FBI (ou `dist/JGL.3dsx` dans `/3ds/`).
2. Copier les jeux dans `/jgl/games/` (commencer par `dist/demo.jar`).
3. Ouvrir JGL depuis le menu HOME (ou le Homebrew Launcher pour le `.3dsx`).

Langues : français et anglais (langue de la console par défaut, modifiable dans Réglages).

## Commandes
| Launcher | | En jeu | |
|---|---|---|---|
| Haut / Bas | choisir | Croix / stick | directions |
| Gauche / Droite | onglets | A | OK |
| L | options du jeu | L / R | touches gauche / droite |
| A | jouer | B, X, Y | 0, *, # |
| X / Y | recherche / touches | SELECT | mode stylet |
| START | quitter | START + SELECT | quitter le jeu |

Si un jeu ne marche pas : essayer une autre taille d'écran, puis lire `/jgl/log.txt`.

## Son
Il faut le fichier `/3ds/dspfirm.cdc` sur la carte SD : menu Rosalina (L + Bas + SELECT) > Miscellaneous options > Dump DSP firmware.
Formats : MIDI, WAV, tonalités MMAPI, sonneries Nokia.

## Compiler
`build.bat` (devkitPro + JDK 17 + Python). Mettre aussi dans `tools/` les programmes `makerom.exe` (projet 3DSGuy/Project_CTR) et `bannertool.exe` (projet Steveice10/bannertool).
`host/build.bat` compile le banc d'essai PC.

## Code
- `source/vm.c`, `interp.c` : machine virtuelle Java (classes, GC, threads, bytecode)
- `source/native.c`, `gfx.c`, `util.c` : fonctions natives, dessin, ZIP/PNG
- `source/audio.c`, `image.c` : son, JPEG (`stb_image.h`, domaine public)
- `source/ui.c`, `main.c` : launcher et plateforme 3DS
- `javalib/` : API J2ME en Java, compilée dans `romfs/classes.jar`
- `test/` : jeu de démonstration et auto-tests

## Pas encore géré
3D (M3G), réseau, sons MP3 et AMR.

## Licence
Code sous licence MIT (`LICENSE`). Composants tiers : `stb_image.h` (domaine public / MIT), police DejaVu Sans (licence libre).
