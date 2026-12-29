#ifndef Heuristique_hpp
#define Heuristique_hpp

#include "Instance.hpp"
#include "Solution.hpp"
#include <vector>
#include <iostream>
#include <random>
#include <chrono>


struct CandidatPourInsertion {
	int poi_id;
	int jour;
	size_t pos;
	float interet;
};

Solution* Resoudre_Heuristique(Instance* instance);

float evaluer_jour(Instance* instance, int d, int hotel_depart, int hotel_arrivee, vector<int>& sequence_pois);
void Two_optSwap(vector<int>& sequence_pois, int i, int j);
bool two_opt(Solution* sol, Instance* instance);
bool insertion_gloutonne(Solution* sol, Instance* instance, vector<bool>& est_visite, float alpha, mt19937& gen);
bool swap_1_1(Solution* sol, Instance* instance, vector<bool>& est_visite);
void recherche_locale(Solution* sol, Instance* instance, mt19937& gen);
vector<vector<bool>> calculer_peut_finir(Instance* instance);
Solution* construction_randomisee(Instance* instance, const vector<vector<bool>>& peut_finir, float alpha_hotel, float alpha_poi, mt19937& gen);
Solution* Resoudre_GRASP(Instance* instance, double temps_limite_sec);

#endif