#ifndef Heuristique_hpp
#define Heuristique_hpp

#include "Instance.hpp"
#include "Solution.hpp"

Solution* Resoudre_Heuristique(Instance* instance);

float evaluer_jour(Instance* instance, int d, int hotel_depart, int hotel_arrivee, vector<int>& sequence_pois);

#endif