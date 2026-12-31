#include "ils.hpp"
#include <vector>
#include <algorithm>

using namespace std;

static vector<int> ChoisirHotels(Instance* inst)
{
    int n = inst->get_Nombre_Jour();
    int H = inst->get_Nombre_Hotel();
    int arr = inst->get_Id_Hotel_Arrivee();

    // ok[j][h] = vrai si, depuis l'hôtel h au début du jour j, on peut finir à l'arrivée
    vector<vector<bool>> ok(n + 1, vector<bool>(H, false));
    ok[n][arr] = true;
    for (int j = n - 1; j >= 0; j--)
        for (int h = 0; h < H; h++)
            for (int g = 0; g < H; g++)
                if (ok[j + 1][g] && inst->get_distance_Hotel_Hotel(h, g) <= inst->get_POI_Duree_Max_Voyage(j))
                    ok[j][h] = true;

    // On avance en prenant le premier hôtel valide
    vector<int> nuits;
    int cur = inst->get_Id_Hotel_depart();
    for (int j = 0; j < n - 1; j++)
    {
        for (int g = 0; g < H; g++)
            if (ok[j + 1][g] && inst->get_distance_Hotel_Hotel(cur, g) <= inst->get_POI_Duree_Max_Voyage(j))
            {
                nuits.push_back(g);
                cur = g;
                break;
            }
    }
    return nuits;
}



Solution* Resoudre_ILS(Instance* instance)
{
    Solution* sol = new Solution();

    int Nombre_Jour = instance->get_Nombre_Jour();

    // 1. Hôtels de nuit (Nombre_Jour - 1 éléments, étapes toutes faisables)
    sol->v_Id_Hotel_Intermedaire = ChoisirHotels(instance);

    // 2. Une liste de POIs vide par jour
    sol->v_v_Sequence_Id_Par_Jour.assign(Nombre_Jour, vector<int>());  // matrice dont chaque ligne est un vecteur vide 

    // 3. Une date de départ par jour
    sol->v_Date_Depart.assign(Nombre_Jour, 0.0f);

    // 4. Aucun POI visité, donc score nul
    sol->i_valeur_fonction_objectif = 0;

    return sol;
}