# JGL - Java Games Launcher (Nintendo 3DS)

**Français** | [English](README.en.md)

Lance des jeux Java de téléphone (J2ME / MIDP 2.0, fichiers `.jar`) sur Nintendo 3DS.

**Projet open source**, sous licence MIT (voir `LICENSE`) : chacun peut utiliser, modifier et partager le code librement. Les contributions sont les bienvenues.

**État : fonctionnel à environ 85 %.** La plupart des jeux 2D se lancent et se jouent. Les jeux en 3D (M3G), le réseau et certains formats audio ne sont pas encore gérés (voir [Limites](#limites)).

Aucun jeu n'est fourni : utilisez uniquement des jeux que vous possédez.

<p align="center">
  <img src="docs/captures/01_accueil.png" width="400" alt="Écran d'accueil">
  <img src="docs/captures/02_jaquettes.png" width="400" alt="Bibliothèque en jaquettes">
</p>

## Consoles

- **Old 3DS / 2DS** : c'est la console visée, et JGL a été optimisé pour elle.
- **New 3DS / New 2DS XL** : JGL marche aussi, et plus vite grâce au processeur plus rapide, qu'il active tout seul.
- **Émulateur [Azahar](https://azahar-emu.org/)** : le développement et les tests ont été faits avec Azahar sur PC, puis sur une vraie 3DS.

Il faut une console avec un firmware modifié (Luma3DS).

## Installer

1. Télécharger `JGL.cia` dans les [Releases](https://github.com/Lamine10x/JGL/releases/latest) (ou prendre `dist/JGL.cia`), le copier sur la carte SD et l'installer avec FBI. Pour le Homebrew Launcher, copier plutôt `dist/JGL.3dsx` dans `/3ds/`.
2. Copier les jeux `.jar` dans `/jgl/games/` (commencer par `dist/demo.jar`).
3. Ouvrir JGL depuis le menu HOME.

Pour le son, il faut le fichier `/3ds/dspfirm.cdc` : menu Rosalina (L + Bas + SELECT) > Miscellaneous options > Dump DSP firmware.

## Fonctionnalités

### Écran d'accueil
Écran d'accueil au démarrage, avec bannière et jingle dans le menu HOME de la 3DS. Les couleurs de l'accueil suivent le thème choisi.

### Bibliothèque de jeux
- **Deux vues** : les jaquettes, qui montrent une capture de ta dernière partie, ou une liste compacte.
- **Fiche de chaque jeu** : éditeur, version, résolution, mode d'affichage, taille, dernière partie, temps de jeu, note et favori.
- **Onglets** : Tous, Favoris, Récents et Réglages.
- **Recherche** par nom ou par éditeur avec le clavier de la 3DS.
- **Tri** par nom, par note, par temps de jeu ou favoris d'abord.
- **Tactile** : tout se fait aussi au stylet.

| Jaquettes | Liste |
|---|---|
| ![Jaquettes](docs/captures/02_jaquettes.png) | ![Liste](docs/captures/03_liste.png) |
| **Favoris** | **Récents** |
| ![Favoris](docs/captures/06_favoris.png) | ![Récents](docs/captures/07_recents.png) |

### Réglages de chaque jeu
- **Options (L)** : taille d'écran du téléphone (détectée automatiquement), affichage (adapté lissé, adapté net, plein écran, console tournée, image tournée), vitesse, qualité (demi-résolution pour plus de fluidité dans les gros jeux), favori et note de 0 à 5 étoiles.
- **Touches (Y)** : chaque bouton A, B, X, Y, L, R peut devenir une touche du téléphone (0-9, *, #, menus, flèches, toucher l'écran). Les diagonales 1 3 7 9 sont aussi disponibles. JGL propose des touches adaptées à chaque jeu.

| Options du jeu | Touches du jeu |
|---|---|
| ![Options](docs/captures/04_options.png) | ![Touches](docs/captures/05_touches.png) |

### En jeu
- **Clavier de téléphone** sur l'écran du bas : touches 0-9, * et #, menus gauche et droite, OK.
- **Mode stylet** (SELECT) pour les jeux tactiles.
- **Compteur d'images par seconde** (START).
- **Sauvegardes** des jeux (RecordStore) dans `/jgl/saves/`.
- **Son** : MIDI, WAV, tonalités MMAPI et sonneries Nokia.

| Chargement | En jeu (démo incluse) |
|---|---|
| ![Chargement](docs/captures/09_chargement.png) | ![En jeu](docs/captures/10_en_jeu.png) |

Si un jeu plante, JGL explique pourquoi et propose de réessayer avec une autre taille d'écran. Le détail est écrit dans `/jgl/log.txt`.

![Erreur](docs/captures/11_erreur.png)

### 11 thèmes animés
Bleu, Violet, Rouge, Orange, Vert, Rose, Lollipop, Cyberpunk, Noir, Blanc et B&W. Chaque thème a son propre décor animé : bulles, étoiles, braises, feuilles, lucioles, cœurs, sucettes, pluie néon, neige, blocs…

![Thèmes](docs/captures/13_themes.png)

L'écran d'accueil prend aussi les couleurs du thème :

![Accueil selon le thème](docs/captures/14_accueil_themes.png)

### Effet 3D
Avec le curseur 3D, les jaquettes et le titre sortent de l'écran et le décor recule. La 3D se coupe à l'accueil et pendant les jeux.

| Image gauche / droite | Vue anaglyphe (lunettes rouge-cyan) |
|---|---|
| ![3D stéréo](docs/captures/17_3d_stereo.png) | ![3D anaglyphe](docs/captures/16_3d_anaglyphe.png) |

### Ambiance
- Musique d'ambiance originale dans le menu, en version douce pour les thèmes clairs et plus mélancolique pour les thèmes sombres. Elle se coupe pendant les jeux.
- Sons du menu.
- Animations fluides, que l'on peut désactiver.

### Langues
Français et anglais. Par défaut, JGL prend la langue de la console, et on peut la changer dans les Réglages.

| Réglages | English |
|---|---|
| ![Réglages](docs/captures/08_reglages.png) | ![English](docs/captures/12_english.png) |

## Commandes

| Launcher | | En jeu | |
|---|---|---|---|
| Gauche / Droite | changer de jeu (jaquettes) | Croix / stick | directions |
| Haut / Bas | changer d'onglet (jaquettes) | A | OK |
| L | options du jeu | L / R | menus gauche / droite |
| Y | touches du jeu | B, X, Y | 0, *, # |
| X | rechercher | SELECT | mode stylet |
| A | jouer | START | compteur FPS |
| START | quitter | START + SELECT | quitter le jeu |

Les touches en jeu peuvent être changées pour chaque jeu (bouton Y dans la bibliothèque).

## Limites

- Jeux en 3D (M3G / Mascot Capsule) : pas encore gérés.
- Réseau : pas géré.
- Sons MP3 et AMR : pas gérés.
- Les très gros jeux peuvent être lents sur Old 3DS. L'option Qualité (demi-résolution) aide.

## Compiler

`build.bat` (devkitPro + JDK 17 + Python). Mettre aussi dans `tools/` les programmes `makerom.exe` (projet 3DSGuy/Project_CTR) et `bannertool.exe` (projet Steveice10/bannertool).
`host/build.bat` compile le banc d'essai PC.

## Code

- `source/vm.c`, `interp.c` : machine virtuelle Java (classes, GC, threads, bytecode)
- `source/native.c`, `gfx.c`, `util.c` : fonctions natives, dessin, ZIP/PNG
- `source/audio.c`, `image.c` : son, JPEG (`stb_image.h`, domaine public)
- `source/ui.c`, `ui_fond.h`, `music.h`, `main.c` : launcher, thèmes animés, musique et plateforme 3DS
- `javalib/` : API J2ME en Java, compilée dans `romfs/classes.jar`
- `test/` : jeu de démonstration et auto-tests

Les jeux visibles sur les captures sont des exemples inventés pour la présentation.

## Licence

Code sous licence MIT (`LICENSE`). Composants tiers : `stb_image.h` (domaine public / MIT), police DejaVu Sans (licence libre).
