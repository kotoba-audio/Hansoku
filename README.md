<p align="center">
  <img src="docs/assets/hansoku.png" alt="Hansoku, effet demi-vitesse" width="100%">
</p>

<h1 align="center">Hansoku <sub>半速</sub></h1>

<p align="center">
  <b>L'effet demi-vitesse, calé sur le tempo de ton projet.</b><br>
  VST3 · AU · Standalone — C++20 et JUCE 8
</p>

<p align="center">
  <a href="https://github.com/kotoba-audio/Hansoku/actions/workflows/ci.yml"><img src="https://github.com/kotoba-audio/Hansoku/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  <img src="https://img.shields.io/badge/JUCE-8.0.15-black" alt="JUCE 8.0.15">
  <img src="https://img.shields.io/badge/C%2B%2B-20-black" alt="C++20">
  <img src="https://img.shields.io/badge/Windows%20%C2%B7%20macOS%20%C2%B7%20Linux-black" alt="Windows, macOS, Linux">
</p>

---

**Hansoku** (半速, « demi-vitesse ») ralentit n'importe quel son : boucles, instruments virtuels, entrée live. Un synthé devient une basse lourde, un piano une mélodie trap au ralenti, les percussions s'épaississent. Tu l'ajoutes sur une piste et ça marche, sans réglage.

## Fonctionnalités

| | |
|---|---|
| ⏻ **Power** | Bascule instantanée, ou fondu d'entrée et de sortie de 1/4 à 16 mesures. Automatisable dans le DAW. |
| ⏱ **3 vitesses** | **2x** demi-vitesse classique · **1.5x** quintes et triolets · **4x** lecture en quad-time. |
| 🔁 **Boucle** | De 1/16 à 8 mesures, calée sur le tempo et la position de l'hôte. |
| 🎚 **Bandes** | Ralentis tout le signal, ou seulement les graves, les médiums ou les aigus. Deux fréquences de coupure réglables et un **Solo** pour n'entendre que la bande ralentie. |
| 🌗 **Mix** | Dosage entre le son d'origine et le son ralenti. |
| 〰 **Smooth** | Longueur du fondu à chaque redémarrage de boucle (1 à 50 ms), avec 4 modes : **Percussive** (attaques nettes), **Sustain** (notes tenues sans creux), **FX** (l'ancienne boucle repart à l'envers) et **Swell** (la nouvelle boucle monte progressivement). |
| 🪟 **Interface** | Style du site Kotoba Audio : noir, verre dépoli, Outfit. Redimensionnable de 75 à 200 %. |

## Comment ça marche

Le son entrant est écrit dans un tampon circulaire. À chaque cycle de boucle, aligné sur la grille de temps de l'hôte, la tête de lecture part du son en direct puis avance à la vitesse choisie : elle prend donc de plus en plus de retard sur l'entrée. Au cycle suivant elle revient à zéro, et l'ancienne tête est fondue en quelques millisecondes. La lecture utilise une interpolation Hermite à 4 points, ce qui coûte **2 échantillons de latence**, déclarés à l'hôte.

Sans informations de tempo (hôte à l'arrêt, application standalone), le plugin tourne à 120 bpm.

## Compilation

**Prérequis** : CMake ≥ 3.25 et un compilateur C++20 (Clang 14+, GCC 11+, MSVC 2022). Ninja est recommandé. JUCE est téléchargé par CMake (`FetchContent`, tag épinglé), rien à installer à la main.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

macOS Universal : ajouter `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"`.

Les binaires sont dans `build/Hansoku_artefacts/Release/{VST3,AU,Standalone}` (AU : macOS uniquement).

<details>
<summary>Linux : dépendances système de JUCE</summary>

```sh
sudo apt install libasound2-dev libjack-jackd2-dev libfreetype-dev libfontconfig1-dev \
  libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev \
  libxrender-dev libgtk-3-dev libglu1-mesa-dev mesa-common-dev
```
</details>

| Option CMake | Défaut | Rôle |
|---|---|---|
| `HANSOKU_BUILD_TESTS` | `ON` | Test du DSP (`HansokuDspTest`) et rendu hors écran de l'interface (`HansokuSnapshot`) |

### Aperçu de l'interface sans DAW

```sh
./build/tests/HansokuSnapshot_artefacts/Release/HansokuSnapshot ui.png 2
```

Le dernier argument est l'échelle du rendu. L'image de ce README est produite ainsi.

## Intégration continue

- **CI** (`ci.yml`) : compilation et tests sur Linux, macOS (Universal) et Windows, puis validation du VST3 avec [pluginval](https://github.com/Tracktion/pluginval) (niveau 5).
- **Build VST3** (`build-vst3.yml`) : à chaque push sur `main`, le VST3 est compilé pour les trois systèmes et publié dans une release `v<version>-build.<n>`.

## Arborescence

```
src/
├── dsp/      HalfSpeed.h : tampon, lecture Hermite, filtres de bandes (C++ pur, sans JUCE)
├── plugin/   processeur, paramètres, éditeur
└── ui/       thème Kotoba, contrôles (knob, sélecteur), look-and-feel
resources/fonts/   Outfit et Noto Sans JP (sous-ensemble), licences OFL
tests/             test du DSP, outil de capture de l'interface
```

## Licence

Code sous licence MIT (voir `LICENSE`). JUCE est distribué sous licence AGPLv3 ou commerciale : vérifie ce que cela implique avant de distribuer des binaires.

Polices : Outfit et Noto Sans JP, SIL OFL 1.1 (`resources/fonts/OFL-*.txt`).

<p align="center"><sub>Fait par <a href="https://github.com/kotoba-audio">Kotoba Audio</a></sub></p>
