Ce projet implémente un algorithme de segmentation d'image en niveaux de gris vers une image binaire (noir et blanc). L'approche utilisée repose sur la modélisation de l'image sous forme de graphe et la résolution du problème par l'algorithme du **Flot Maximum / Coupe Minimale** (Max-Flow / Min-Cut).

## Description

L'application transforme une image PGM (format P2 ASCII) en un graphe où :
* Chaque pixel est un nœud.
* Deux nœuds terminaux sont ajoutés : une **Source (S)** (représentant l'encre noire) et un **Puits (P)** (représentant le papier blanc).
* Les capacités des arcs entre pixels voisins dépendent de la similarité de leur intensité (formule gaussienne).
* Les capacités des arcs reliant les pixels à S ou P dépendent de l'intensité brute du pixel.

L'algorithme sature le graphe de "flot" (simulant de l'encre). La coupe minimale (les tuyaux saturés qui coupent le graphe en deux) définit la segmentation optimale entre les zones sombres et claires.

## Installation et Compilation

Le projet ne nécessite aucune librairie externe (Standard C++11 ou supérieur).

Pour compiler le projet, utilisez la commande `make` à la racine du répertoire :

make


Cela générera un exécutable nommé `segmentation`.

Pour nettoyer les fichiers de compilation :


make clean


## Utilisation

La commande s'utilise de la manière suivante :


./segmentation <input.pgm> [sigma] [alpha] [H] [output.pgm]


### Paramètres

| Paramètre   | Type      | Défaut         | Description |
|-------------|-----------|----------------|-------------|
| `input.pgm` | Fichier   | **Requis**     | Chemin vers l'image source (doit être au format PGM P2 ASCII). |
| `sigma`     | Float     | `5.0`          | Sensibilité au contraste local. Plus sigma est petit, plus l'algo est sensible aux bords. |
| `alpha`     | Float     | `400.0`        | Attachement aux bornes. Poids de la connexion à la Source/Puits. |
| `H`         | Int       | `100`          | Facteur d'échelle pour convertir les capacités réelles en entiers. |
| `output.pgm`| String    | `segmented.pgm`| Nom du fichier de sortie généré. |

### Exemples d'exécution

**Utilisation basique (paramètres par défaut) :**


./segmentation baboon.ascii.pgm


**Avec des paramètres personnalisés (pour tester la sensibilité) :**


./segmentation baboon.ascii.pgm 3.0 200.0 100 resultat_test.pgm


## Structure du projet

  * **`main.cpp`** : Point d'entrée. Gère les arguments de la ligne de commande et orchestre le processus.
  * **`graphe.h` / `graphe.cpp`** :
      * Gestion du chargement/sauvegarde PGM.
      * Construction du graphe et calcul des capacités ($H \cdot e^{\dots}$ et $-\alpha \ln(\dots)$).
      * Implémentation de l'algorithme de **Flot Max** (basé sur des parcours en largeur BFS pour trouver les chemins augmentants).
      * Calcul de la **Coupe Min** (Min-Cut) via l'accessibilité résiduelle.
  * **`pixel.h`** : Structure de données représentant un nœud du graphe (intensité, voisins, flots et capacités).
  * **`makefile`** : Script de compilation.

## Détails d'implémentation

  * **Gestion du flot inverse** : Conformément à l'algorithme d'Edmonds-Karp, lorsqu'un arc est saturé au-delà de sa capacité, le flux excédentaire est "poussé" en arrière sur l'arc inverse (`f_vu`) pour respecter la conservation du flot.
  * **Voisinage** : Le graphe est représenté implicitement sous forme de tableau 1D pour optimiser la mémoire, avec une gestion des 4 voisins (Nord, Sud, Est, Ouest) + Source + Puits.
  * **Format PGM** : Le parseur prend en charge le format P2 (ASCII).

## Auteurs

  * **[Sufaj Blendi.               p2207975]**
  * **[Woldeyohannes Binyam Eyob.       p2306986]**

Université Claude Bernard - Lyon 1
LIFAPC - Licence Informatique