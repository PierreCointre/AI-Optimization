#ifndef BranchAndBound_hpp
#define BranchAndBound_hpp

#include "Instance.hpp"
#include "Solution.hpp"
#include <stdio.h>

enum class TypeLieu { HOTEL, POI };

struct Etape {
    TypeLieu type;
    int id;
};

class BranchAndBound {
private:
    Instance& inst;
    int meilleur_score = -1;
    std::vector<std::vector<Etape>> meilleur_itineraire; // Un vecteur d'étapes par jour

    std::vector<bool> poi_visite;
    std::vector<std::vector<Etape>> itineraire_actuel;

    void explorer(int jour, int lieu_id, TypeLieu type_actuel, float heure_actuelle, int score_actuel);

public:
    BranchAndBound(Instance& instance);
    void resoudre();
};



#endif