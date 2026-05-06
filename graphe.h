#ifndef GRAPHE_H
#define GRAPHE_H

#include "pixel.h"
#include <vector>
#include <string>

struct Graphe
{
    std::vector<Pixel> pixels;
    int L, C;
    int idx_source;
    int idx_puit;

    // paramètres
    double sigma = 5.0;
    double alpha = 400.0;
    int H = 100;
    const double EPS = 1e-12;

    Graphe(const char *filename, double sigma_=5.0, double alpha_=400.0, int H_=100);

    // fonctions utilitaires
    int indice(int i, int j) const;
    int ligne(int indice) const;
    int colonne(int indice) const;
    int voisin_index(int i, int j, int v) const;

    // initialisations
    void build_capacities();
    // calcul du flot maximum en utilisant l'augmentation par BFS (algorithme de type Edmonds–Karp, implémenté sur une représentation par tableaux)
    long long maxflow();

    // utilitaires d'accès et de capacités résiduelles
    double residual_capacity(int u, int v) const;
    void add_flow(int u, int v, double delta);

    // coupe minimale et sortie
    std::vector<char> mincut_reachable() const;
    void write_segmented(const std::string &outpath, const std::vector<char> &reachable) const;
};

#endif // GRAPHE_H
