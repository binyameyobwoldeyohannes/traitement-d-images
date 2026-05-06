#ifndef PIXEL_H
#define PIXEL_H

#include <cmath>

struct Pixel
{
    float intensite;
    int voisin[6];      // 0 : Ouest, 1 : Est, 2 : Nord, 3 : Sud, 4 : Source, 5 : Puit
    float flot[6];      // flot sur les arcs sortants (même ordre)
    float capacite[6];  // capacité des arcs sortants (même ordre)
};

// directions
inline int opposite_dir(int d) {
    // 0<->1, 2<->3, 4 et 5 n'ont pas d'opposé naturel stocké dans les pixels
    switch(d) {
        case 0: return 1;
        case 1: return 0;
        case 2: return 3;
        case 3: return 2;
        default: return -1;
    }
}

#endif // PIXEL_H
