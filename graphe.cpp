#include "graphe.h"
#include <cassert>
#include <cmath>
#include <fstream>
#include <iostream>
#include <queue>
#include <algorithm>
#include <cstdint>
#include <limits>


static bool read_next_token(std::istream& in, std::string& tok)
{
    tok.clear();
    while (true) {
        if (!(in >> tok)) return false;
        if (tok.size() > 0 && tok[0] == '#') {
            std::string rest;
            std::getline(in, rest);
            continue;
        }
        return true;
    }
}

// constructeur
Graphe::Graphe(const char *filename, double sigma_, double alpha_, int H_)
    : sigma(sigma_), alpha(alpha_), H(H_)
{
    std::cout << "chargement de " << filename << "\n";
    std::ifstream image(filename);
    if (!image.good()) {
        std::cerr << "Erreur : impossible d'ouvrir " << filename << "\n";
        std::exit(1);
    }

    // lecture de l'en-tête
    std::string tok;

    if (!read_next_token(image, tok)) {
        std::cerr << "Erreur : fichier vide\n";
        std::exit(1);
    }

    if (tok != "P2") {
        std::cerr << "Erreur : format non supporte. Attendu P2, trouve " << tok << "\n";
        std::exit(1);
    }

    // largeur C
    if (!read_next_token(image, tok)) { std::cerr << "Erreur lecture largeur\n"; std::exit(1); }
    C = std::stoi(tok);

    // hauteur L
    if (!read_next_token(image, tok)) { std::cerr << "Erreur lecture hauteur\n"; std::exit(1); }
    L = std::stoi(tok);

    // valeur maximale
    if (!read_next_token(image, tok)) { std::cerr << "Erreur lecture maxval\n"; std::exit(1); }
    int maxval = std::stoi(tok);

    if (C <= 0 || L <= 0 || maxval <= 0) {
        std::cerr << "Erreur : entete PGM invalide. C=" << C << " L=" << L << " max=" << maxval << "\n";
        std::exit(1);
    }

    std::cout << C << " colonnes et " << L << " lignes (max=" << maxval << ")\n";

    // allocation
    pixels.resize(L * C);

    // lecture des intensités
    for (int i = 0; i < L * C; ++i) {
        if (!read_next_token(image, tok)) {
            std::cerr << "Erreur : le fichier PGM ne contient pas assez de pixels.\n";
            std::exit(1);
        }
        double val = std::stod(tok);
        pixels[i].intensite = float(val);
    }

    image.close();

    idx_source = L * C;
    idx_puit   = L * C + 1;

    // initialisation voisins & flots
    for (int i = 0; i < L; ++i) {
        for (int j = 0; j < C; ++j) {

            int id = indice(i, j);
            Pixel& p = pixels[id];

            for (int v = 0; v < 6; ++v)
                p.voisin[v] = voisin_index(i, j, v);

            for (int v = 0; v < 6; ++v) {
                p.flot[v] = 0.0f;
                p.capacite[v] = 0.0f;
            }
        }
    }

    build_capacities();

    std::cout << "Construction terminee. L=" << L << " C=" << C << "\n";
}


int Graphe::indice(int i, int j) const
{
    if (i < 0 || i >= L) return -1;
    if (j < 0 || j >= C) return -1;
    return i * C + j;
}
int Graphe::ligne(int indice) const { return indice / C; }
int Graphe::colonne(int indice) const { return indice % C; }

int Graphe::voisin_index(int i, int j, int v) const
{
    switch (v)
    {
        case 0: return indice(i, j - 1); // Ouest
        case 1: return indice(i, j + 1); // Est
        case 2: return indice(i - 1, j); // Nord
        case 3: return indice(i + 1, j); // Sud
        case 4: return idx_source;
        case 5: return idx_puit;
        default: return -1;
    }
}

// build capacities
void Graphe::build_capacities()
{
    double two_sigma2 = 2.0 * sigma * sigma;
    const int CAP_MAX = std::numeric_limits<int>::max();

    for (int i = 0; i < L; ++i) {
        for (int j = 0; j < C; ++j) {

            int id = indice(i, j);
            Pixel &p = pixels[id];

            for (int k = 0; k < 4; ++k) {

                int v = p.voisin[k];

                if (v != -1) {
                    double diff = double(p.intensite) - double(pixels[v].intensite);
                    double val = std::exp(-(diff * diff) / two_sigma2); // dans (0,1]
                    long long cap = std::llround(double(H) * val);

                    if (cap < 0) cap = 0;
                    if (cap > CAP_MAX) cap = CAP_MAX;

                    p.capacite[k] = float(cap);
                }
                else {
                    p.capacite[k] = 0.0f;
                }

                p.flot[k] = 0.0f;
            }

            // source -> pixel (4)
            {
                double Ip   = p.intensite;
                double frac = Ip / 255.0;
                frac = std::max(EPS, std::min(1.0 - EPS, frac));

                double capS   = -alpha * std::log(frac);
                long long cap = std::llround(capS);

                if (cap < 0) cap = 0;
                if (cap > CAP_MAX) cap = CAP_MAX;

                p.capacite[4] = float(cap);
                p.flot[4]     = 0.0f;
            }

            // pixel -> puit (5)
            {
                double Ip   = p.intensite;
                double frac = (255.0 - Ip) / 255.0;
                frac = std::max(EPS, std::min(1.0 - EPS, frac));

                double capP   = -alpha * std::log(frac);
                long long cap = std::llround(capP);

                if (cap < 0) cap = 0;
                if (cap > CAP_MAX) cap = CAP_MAX;

                p.capacite[5] = float(cap);
                p.flot[5]     = 0.0f;
            }
        }
    }
}



// Capacité résiduelle pour u->v :
// - pour les arcs S->p : Cap(S,p) - F(S,p)
// - pour les arcs p->P : Cap(p,P) - F(p,P)
// - pour les arcs p->q (les deux directions présentes) : Cap(p,q) - F(p,q) + F(q,p)
double Graphe::residual_capacity(int u, int v) const
{
    // u ou v peut être source/puit
    // cas : arête de la source vers un pixel (u == idx_source)
    if (u == idx_source && v >= 0 && v < L*C) {
        const Pixel &pv = pixels[v];
        double cap = pv.capacite[4];
        double f = pv.flot[4];
        double res = cap - f;
        return res > 0.0 ? res : 0.0;
    }
    // cas : arête d'un pixel vers le puit (v == idx_puit)
    if (v == idx_puit && u >= 0 && u < L*C) {
        const Pixel &pu = pixels[u];
        double cap = pu.capacite[5];
        double f = pu.flot[5];
        double res = cap - f;
        return res > 0.0 ? res : 0.0;
    }
    // cas : pixel -> pixel (les deux doivent être des indices de pixel valides)
    if (u >= 0 && u < L*C && v >= 0 && v < L*C) {
        const Pixel &pu = pixels[u];
        // trouver la direction k de u vers v
        int k = -1;
        for (int d = 0; d < 4; ++d) if (pu.voisin[d] == v) { k = d; break; }
        if (k == -1) return 0.0; // pas d'arête directe
        double cap_uv = pu.capacite[k];
        double f_uv = pu.flot[k];
        int opp = opposite_dir(k);
        double f_vu = 0.0;
        if (opp != -1) f_vu = pixels[v].flot[opp];
        double res = cap_uv - f_uv + f_vu;
        return res > 0.0 ? res : 0.0;
    }
    return 0.0;
}

// ajout de flot sur une arête u->v par delta
// On implémentons la sémantique :
// - Si de la capacité existe sur u->v, on augmente F(u,v).
// - Si l'augmentation de F(u,v) dépasserait Cap(u,v), on sature F(u,v) à Cap(u,v)
//   et l'excès est soustrait de F(v,u) (c.-à-d. on annule du flot sur l'arc inverse).
void Graphe::add_flow(int u, int v, double delta)
{
    if (delta <= 0.0)
        return;

    // cas 1 : source -> pixel
    if (u == idx_source && v >= 0 && v < L*C) {
        Pixel &pv = pixels[v];

        float &f_sv = pv.flot[4];
        float cap   = pv.capacite[4];

        f_sv += static_cast<float>(delta);
        if (f_sv > cap)
            f_sv = cap;

        return;
    }

    // cas 2 : pixel -> puit
    if (v == idx_puit && u >= 0 && u < L*C) {
        Pixel &pu = pixels[u];

        float &f_up = pu.flot[5];
        float cap   = pu.capacite[5];

        f_up += static_cast<float>(delta);
        if (f_up > cap)
            f_up = cap;

        return;
    }

    // cas 3 : pixel -> pixel
    if (u >= 0 && u < L*C && v >= 0 && v < L*C) {

        Pixel &pu = pixels[u];

        // trouver direction k telle que u.voisin[k] = v
        int k = -1;
        for (int d = 0; d < 4; ++d)
            if (pu.voisin[d] == v)
                k = d;

        if (k == -1)
            return;

        float cap_uv   = pu.capacite[k];
        float &f_uv    = pu.flot[k];
        int opp        = opposite_dir(k);
        float &f_vu    = pixels[v].flot[opp];

        // augmenter le flot direct
        f_uv += static_cast<float>(delta);

        // dépassement : reporter l'excès dans le flot inverse
        if (f_uv > cap_uv) {
            float overflow = f_uv - cap_uv;
            f_uv = cap_uv;

            // réduire le flot inverse (jamais en dessous de 0)
            if (f_vu >= overflow)
                f_vu -= overflow;
            else
                f_vu = 0.0f;
        }

        return;
    }
}


// pour trouver chemins augmentants
long long Graphe::maxflow()
{
    int N = L * C + 2;
    int source = idx_source;
    int sink = idx_puit;
    long long total_flow = 0;

    // tableau parent pour reconstruire le chemin
    std::vector<int> parent(N, -1);

    int iterations = 0;

    while (true) {

        // pour trouver un chemin
        std::fill(parent.begin(), parent.end(), -1);
        std::queue<int> q;
        q.push(source);
        parent[source] = source;

        while (!q.empty() && parent[sink] == -1) {
            int u = q.front(); q.pop();

            if (u == source) {
                for (int v = 0; v < L*C; ++v) {
                    if (parent[v] != -1) continue;
                    if (residual_capacity(u, v) > 0.0) {
                        parent[v] = u;
                        q.push(v);
                        if (v == sink) break;
                    }
                }
            }
            else if (u != sink) {
                const Pixel &pu = pixels[u];
                for (int d = 0; d < 4; ++d) {
                    int v = pu.voisin[d];
                    if (v == -1) continue;
                    if (parent[v] != -1) continue;
                    if (residual_capacity(u, v) > 0.0) {
                        parent[v] = u;
                        q.push(v);
                        if (v == sink) break;
                    }
                }

                if (parent[sink] == -1 &&
                    residual_capacity(u, sink) > 0.0)
                {
                    parent[sink] = u;
                }
            }
        }

        if (parent[sink] == -1) break;

        // calcul du goulot d'étranglement
        double bottleneck = 1e100;
        int v = sink;
        while (v != source) {
            int u = parent[v];
            double r = residual_capacity(u, v);
            bottleneck = std::min(bottleneck, r);
            v = u;
        }

        if (bottleneck <= 0.0) break;

        v = sink;
        while (v != source) {
            int u = parent[v];
            add_flow(u, v, bottleneck);
            v = u;
        }

        long long inc = (long long) std::llround(bottleneck);
        total_flow += inc;

        iterations++;
    }

    // affichage demandé
    std::cout << "Nombre d'iterations : " << iterations << "\n";

    return total_flow;
}


// mincut reachable
std::vector<char> Graphe::mincut_reachable() const
{
    int N = L * C + 2;
    std::vector<char> seen(N, 0);
    std::queue<int> q;
    q.push(idx_source);
    seen[idx_source] = 1;

    while (!q.empty()) {
        int u = q.front(); q.pop();
        if (u == idx_puit) continue;
        if (u == idx_source) {
            for (int v = 0; v < L*C; ++v) {
                if (!seen[v] && residual_capacity(u, v) > 0.0) {
                    seen[v] = 1;
                    q.push(v);
                }
            }
        } else {
            const Pixel &pu = pixels[u];
            for (int d = 0; d < 4; ++d) {
                int v = pu.voisin[d];
                if (v == -1) continue;
                if (!seen[v] && residual_capacity(u, v) > 0.0) {
                    seen[v] = 1;
                    q.push(v);
                }
            }
            // vers le puit
            if (!seen[idx_puit] && residual_capacity(u, idx_puit) > 0.0) {
                seen[idx_puit] = 1;
                q.push(idx_puit);
            }
        }
    }
    return seen;
}

// écrire image segmentée
void Graphe::write_segmented(const std::string &outpath, const std::vector<char> &reachable) const
{
    std::ofstream out(outpath);
    if (!out.good()) {
        std::cerr << "Impossible d'ouvrir " << outpath << " pour ecriture\n";
        return;
    }
    out << "P2\n";
    out << C << " " << L << "\n";
    out << 255 << "\n";
    for (int i = 0; i < L; ++i) {
        for (int j = 0; j < C; ++j) {
            int id = indice(i, j);
            int pix = reachable[id] ? 0 : 255;
            out << pix << (j + 1 == C ? "" : " ");
        }
        out << "\n";
    }
    out.close();
}

