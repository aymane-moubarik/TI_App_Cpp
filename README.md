# TP_TI - Traitement d'Images Manuel en C++

Application complète **Win32 en C++** pour le traitement d'images avec implémentation 100% manuelle de tous les filtres. Aucune bibliothèque de traitement d'images externe utilisée — tout codé pixel par pixel depuis zéro, y compris la FFT 2D (algorithme de Cooley-Tukey).

---

## Informations générales

| Champ | Valeur |
|---|---|
| Langage | C (compilé avec g++ via Dev-C++) |
| Interface graphique | API Win32 pure |
| Compilateur | TDM-GCC 4.9.2 / Dev-C++ 5.11 |
| Architecture | 32-bit (`-m32`) |
| Standard | C99 (`-std=c99`) |
| Optimisation | `-O2` |
| Fichier principal | `main.cpp` (~58 Ko, fichier unique) |

---

## Prérequis

- **Windows** (XP / 7 / 10 / 11)
- **Dev-C++ 5.11** avec TDM-GCC 4.9.2 — [Télécharger](https://sourceforge.net/projects/orwelldevcpp/)
- Aucune bibliothèque externe — seulement les DLL système Windows

---

## Compilation & Lancement

### Avec Dev-C++

```
1. Ouvrir Project2.dev dans Dev-C++
2. Compiler et exécuter : F11
```

### En ligne de commande (g++)

```bash
g++ -c main.cpp -o main.o -m32 -std=c99 -O2
g++ main.o -o Project2.exe -m32 -mwindows -lgdi32 -lcomdlg32 -luser32 -lkernel32 -lole32 -loleaut32 -lshlwapi -lcomctl32 -lgdiplus -luuid
```

### Exécutable précompilé

Un exécutable `Project2.exe` est fourni — lançable directement sans compilation sur tout Windows 32/64-bit.

---

## Interface utilisateur

L'interface Win32 native comporte :

- **Deux panneaux d'affichage** côte à côte (500×420 px chacun) :
  - Panneau gauche — Image originale
  - Panneau droit — Image traitée
- **Une barre de menus** complète
- **Une barre d'outils** (28 px)
- **Une barre de statut** (22 px) affichant l'opération en cours

---

## Fonctionnalités

### 📁 Fichier

| Option | Description |
|---|---|
| Ouvrir | Charge une image via `OleLoadPicture` (JPEG, PNG, BMP, GIF, TIFF). Conversion automatique en niveaux de gris `double [0,1]`. |
| Enregistrer | Sauvegarde l'image traitée au format BMP via écriture manuelle des en-têtes. |
| Quitter | Ferme l'application après confirmation. |

---

### 🔧 Opérations ponctuelles

| Opération | Description |
|---|---|
| Contraste | Étirement linéaire de la plage [min, max] → [0, 1]. |
| Histogramme | Affichage de l'histogramme des niveaux de gris dans le panneau droit. |
| Décalage Additif | Ajout d'une constante configurable à chaque pixel (clampé à [0,1]). |
| Inversion | Négatif de l'image : `I_traitée = 1 − I`. |
| Seuillage | Binarisation avec seuil configurable ∈ [0, 1]. |
| Mise à l'échelle Multiplicative | Multiplication par un facteur positif configurable (clampé). |

---

### 🌫️ Bruit

| Opération | Paramètres | Description |
|---|---|---|
| Gaussien | `moyenne`, `variance` | Bruit gaussien généré manuellement par transformation de Box-Muller. |
| Poivre et Sel | `densité ∈ [0,1]` | Bruit impulsionnel : pixels noirs (poivre) et blancs (sel) aléatoires. |

---

### 🔵 Filtres passe-bas

#### Filtres linéaires (convolution manuelle)

| Filtre | Noyau | Description |
|---|---|---|
| Moyenneur 3×3 | `ones(3,3)/9` | Lissage uniforme. |
| Moyenneur 5×5 | `ones(5,5)/25` | Lissage uniforme étendu. |
| Gaussien 3×3 | Noyau binomial 3×3 | Approximation gaussienne compacte. |
| Gaussien 5×5 | Noyau de Pascal 5×5 | Approximation gaussienne étendue. |
| Conique 5×5 | Noyau conique 5×5 | Pondération décroissante depuis le centre. |

#### Filtres non-linéaires

| Filtre | Paramètres | Description |
|---|---|---|
| Médian | `taille n` | Tri par `selection_sort` manuel, padding par réplication, fenêtre n×n. |
| Adaptatif (Wiener) | `taille n` | Lissage adaptatif selon variance locale vs variance globale du bruit. |

---

### 🔴 Filtres passe-haut — Détection de contours

| Filtre | Paramètres | Description |
|---|---|---|
| Gradient | — | Magnitude du gradient par différences finies centrées, normalisée. |
| Sobel | — | Masques Sobel 3×3 en X et Y, magnitude normalisée. |
| Prewitt | — | Masques Prewitt 3×3, magnitude normalisée. |
| Roberts | — | Masques croisés 2×2, magnitude normalisée. |
| Laplacien | `alpha ∈ [0,1]` | Noyau Laplacien paramétré par alpha. |
| Kirsch | — | 8 masques directionnels, réponse maximale retenue. |
| Marr-Hildreth | `sigma`, `seuil` | LoG manuel + détection des passages par zéro. |
| Marr-Hildreth vs Sobel | — | Comparaison côte à côte des deux détecteurs. |
| Canny | `seuil bas`, `seuil haut`, `sigma` | Pipeline complet : lissage → gradient → suppression non-maxima → hystérésis. |

---

### 📊 Filtrage fréquentiel

**FFT 2D implémentée manuellement** via l'algorithme de Cooley-Tukey (radix-2, itératif) avec nombres complexes codés à la main (`struct Cx`).

#### Passe-bas

| Filtre | Paramètres | Description |
|---|---|---|
| Idéal | `D0` | Masque circulaire binaire dans le domaine de Fourier. |
| Butterworth | `D0`, `ordre n` | Transition douce : `H = 1/(1 + (D/D0)^2n)`. |

#### Passe-haut

| Filtre | Paramètres | Description |
|---|---|---|
| Idéal | `D0` | Inverse du passe-bas idéal. |
| Butterworth | `D0`, `ordre n` | `H = 1 − H_PB_Butterworth`. |

#### Filtres avancés

| Filtre | Paramètres | Description |
|---|---|---|
| Rehaussement des HF | `D0`, `facteur k` | `H = 1 + k×(1 − H_PB)` — accentue les détails fins. |
| Passe-Bande | `D1`, `D2` | Laisse passer les fréquences entre D1 et D2. |
| Spectral Local | — | Affiche le spectre log-normalisé `log(1 + |F|)`. |
| Rejet de Bande | `D1`, `D2` | Supprime les fréquences entre D1 et D2. |
| Homomorphique | `γL`, `γH`, `D0`, `c` | Traitement dans le domaine log : sépare illumination et réflectance. |

---

### 🔷 Morphologie mathématique

Élément structurant carré plein, rayon configurable. Toutes les opérations codées manuellement avec padding par réplication.

| Opération | Description |
|---|---|
| Érosion | Minimum local dans le voisinage (2r+1)×(2r+1). |
| Dilatation | Maximum local dans le voisinage. |
| Ouverture | Érosion puis dilatation (supprime les petits objets clairs). |
| Fermeture | Dilatation puis érosion (comble les petits trous sombres). |
| Gradient Interne | `Image − Érosion` (rayon fixe = 2). |
| Gradient Externe | `Dilatation − Image` (rayon fixe = 2). |
| Gradient Morphologique (Beucher) | `Dilatation − Érosion` (rayon fixe = 2). |

---

## Architecture du code

```
main.cpp  (~58 Ko — fichier source unique)
│
├── Structures de données
│   ├── FImg     — Image flottante double [0,1]  { double *data; int w, h; }
│   └── Cx       — Nombre complexe               { double r, i; }
│
├── Utilitaires image
│   ├── fimg_alloc / fimg_free
│   ├── fimg_normalize / fimg_clip
│   ├── save_bmp        — Écriture BMP manuelle (BITMAPFILEHEADER + BITMAPINFOHEADER)
│   └── show_trt        — Affiche l'image traitée + message de statut
│
├── FFT
│   ├── fft1d_manual    — Cooley-Tukey radix-2 itératif
│   ├── fft2d_shift_manual — FFT 2D lignes puis colonnes + fftshift
│   └── cx_mul / cx_add / cx_sub — Arithmétique complexe inline
│
├── Opérations (op_*)   — ~45 fonctions, une par opération de traitement
│
└── WinMain / WndProc   — Point d'entrée Win32 + boucle de messages
```

---

## Bibliothèques Windows utilisées

| Bibliothèque | Usage |
|---|---|
| `gdi32` | Dessin GDI, affichage bitmap |
| `comdlg32` | Boîtes de dialogue Ouvrir/Enregistrer |
| `user32` | Fenêtres, menus, messages Win32 |
| `ole32` / `oleaut32` | Chargement d'images via `OleLoadPicture` |
| `shlwapi` | Utilitaires chemins fichiers |
| `comctl32` | Barre de statut (`StatusBar`) |

---

## Fichiers du projet

| Fichier | Description |
|---|---|
| `main.cpp` | Code source complet (~58 Ko) |
| `Project2.exe` | Exécutable Windows précompilé 32-bit |
| `Project2.dev` | Fichier projet Dev-C++ |
| `Makefile.win` | Makefile généré par Dev-C++ |
| `main.o` | Fichier objet compilé |
| `README.md` | Ce fichier |
| `LICENSE` | Licence MIT |

---

## Notes importantes

- Toutes les images sont traitées en **double précision [0, 1]** — aucune perte de précision intermédiaire.
- La **FFT 2D** est entièrement codée from scratch (Cooley-Tukey radix-2) — zéro dépendance mathématique externe.
- Le chargement d'images utilise **OLE/IPicture** de Windows, ce qui permet de lire JPEG, PNG, BMP, GIF et TIFF nativement.
- Le **filtre médian** utilise un tri par sélection manuel (`selection_sort`) — peut être lent sur de très grandes images.
- La mémoire est gérée manuellement (`calloc` / `free`) — aucun garbage collector.

---

## Licence

Ce projet est distribué sous licence **MIT** — voir le fichier `LICENSE`.

---

## Auteur

Développé dans le cadre d'un **Travail Pratique de Traitement des Images (TP_TI)** — implémentation pédagogique de zéro pour comprendre les algorithmes au niveau le plus fondamental.
