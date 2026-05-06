#include "graphe.h"
#include <iostream>

int main(int argc, char *argv[])
{
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0]
                  << " input.pgm [sigma alpha H output.pgm]\n";
        return 1;
    }

    const char *filename = argv[1];

    double sigma = 5.0;
    double alpha = 400.0;
    int H = 100;
    std::string outname = "segmented.pgm";

    if (argc >= 3) sigma = atof(argv[2]);
    if (argc >= 4) alpha = atof(argv[3]);
    if (argc >= 5) H = atoi(argv[4]);
    if (argc >= 6) outname = argv[5];

    std::cerr << "Parametres: sigma=" << sigma
              << " alpha=" << alpha << " H=" << H << "\n";

    std::cerr << "Chargement de l’image et construction du graphe...\n";
    Graphe G(filename, sigma, alpha, H);

    std::cerr << "Construction terminee. L=" << G.L << " C=" << G.C << "\n";

    // Aperçu des intensités
    std::cerr << "Apercu des premieres intensites : ";
    for (int k = 0; k < std::min(10, G.L * G.C); k++)
        std::cerr << G.pixels[k].intensite << " ";
    std::cerr << "\n";

    // Exemple de capacités
    std::cerr << "Exemple de capacites :\n";
    int id = G.indice(0, 0);
    std::cerr << "Pixel(0,0)->EST = " << G.pixels[id].capacite[1] << "\n";
    std::cerr << "Pixel(0,0)->SUD = " << G.pixels[id].capacite[3] << "\n";
    std::cerr << "Source->(0,0) = " << G.pixels[id].capacite[4] << "\n";
    std::cerr << "(0,0)->Puit = " << G.pixels[id].capacite[5] << "\n";

    std::cerr << "Calcul du maxflow...\n";
    long long flow = G.maxflow();
    std::cerr << "Flux maximum trouve = " << flow << "\n";

    std::cerr << "Extraction du mincut...\n";
    auto reachable = G.mincut_reachable();

    int countSourceSide = 0;
    for (int i = 0; i < G.L * G.C; ++i)
        if (reachable[i]) countSourceSide++;

    std::cerr << "Pixels du cote source : " << countSourceSide
              << "/" << (G.L * G.C) << "\n";

    G.write_segmented(outname, reachable);
    std::cerr << "Image segmentee ecrite dans " << outname << "\n";

    return 0;
}
