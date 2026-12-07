#include "heuristique.hpp"
#include <vector>
#include <limits>
#include <algorithm>

using namespace std;

/* 
* Heuristique gloutonne (plus proche voisin)
* Prends le POI valide le plus proche qui permet encore de rejoindre un hotel à temps.
* Rejoins ensuite l'hotel le plus proche en fin de journée.
*/
Solution* Resoudre_Heuristique(Instance* instance)
{
    // Initialisation de la solution & mise en place des variables
    Solution* sol = new Solution();
    int nb_jours = instance->get_Nombre_Jour();
    int nb_pois = instance->get_Nombre_POI();
    int nb_hotels = instance->get_Nombre_Hotel();
    
    // vecteur de suivi des POIs déjà visités
    std::vector<bool> pois_visite(nb_pois, false);

    // Dimensionnement des structures
	sol->v_v_Sequence_Id_Par_Jour.resize(nb_jours);
    sol->v_Date_Depart.resize(nb_jours);
    if (nb_jours > 1) {
        sol->v_Id_Hotel_Intermedaire.resize(nb_jours - 1);
    }

    int hotel_courant = instance->get_Id_Hotel_depart();
	sol->i_valeur_fonction_objectif = 0;

    // COnstruction de l'itinéraire
    for (int jour = 0; jour < nb_jours; jour++) {
        sol->v_Date_Depart[jour] = 0.0;
        float heure_courante = sol->v_Date_Depart[jour];
        float duree_max = instance->get_POI_Duree_Max_Voyage(jour);

        bool est_a_hotel = true;
        int dernier_poi = -1;

        // Parcours glouton des POIs les plus proches
        while (true) {
            int meilleur_poi = -1;
            float meilleure_dist = numeric_limits<float>::infinity();
            float meilleure_heure_arrivee = 0.0;

            for (int p = 0; p < nb_pois; p++) {
                if (pois_visite[p]) {
                    continue;
                }
                // Calcul de la distance depuis notre position (hotel ou dernier POI)
                float dist_aller;
                if (est_a_hotel) {
                    dist_aller = instance->get_distance_Hotel_POI(hotel_courant, p);
                }
                else {
                    dist_aller = instance->get_distance_POI_POI(dernier_poi, p);
                }

                // Prise en compte de l'attente possible avant ouverture
                float heure_arrivee = max(heure_courante + dist_aller, instance->get_POI_Heure_ouverture(p));
                
                // Vérif fenetre fermeture
                if (heure_arrivee > instance->get_POI_Heure_fermeture(p)) {
                    continue;
                }

                // Calcul du temps min pour rejoindre un hotel valide 
                float dist_retour_min;
                if (jour == nb_jours - 1) {
                    // dernier jour -> hotel imposé
                    dist_retour_min = instance->get_distance_Hotel_POI(instance->get_Id_Hotel_Arrivee(), p);
                }
                else {
                    // autre jour -> on cherche l'hotel le plus proche de notre POI
                    dist_retour_min = numeric_limits<float>::infinity();
                    for (int h = 0; h < nb_hotels; h++) {
                        float d = instance->get_distance_Hotel_POI(h, p);
                        if (d < dist_retour_min) {
                            dist_retour_min = d;
                        }
                    }
                }

                // Validation si aller + visite + retour tiennent dans la durée max du jour
                if ((heure_arrivee + dist_retour_min) <= sol->v_Date_Depart[jour] + duree_max) {
                    if (dist_aller < meilleure_dist) {
                        meilleure_dist = dist_aller;
                        meilleur_poi = p;
                        meilleure_heure_arrivee = heure_arrivee;
                    }
                }

            }

            // Aucun POI atteignable -> fin de journée
            if (meilleur_poi == -1) {
                break;
            }
            
            // Ajout du best POI retenu et maj de l'état courant
            sol->v_v_Sequence_Id_Par_Jour[jour].push_back(meilleur_poi);
            pois_visite[meilleur_poi] = true;
            heure_courante = meilleure_heure_arrivee;
            dernier_poi = meilleur_poi;
            est_a_hotel = false;
            sol->i_valeur_fonction_objectif += instance->get_POI_Score(meilleur_poi);
        }

        // Choix de l'hotel le plus proche en fin de journée (hors dernier jour)
        if (jour<nb_jours-1) {
            int meilleur_hotel = -1;
            float meilleure_dist_hotel = numeric_limits<float>::infinity();

            for (int h = 0; h < nb_hotels; h++) {
                float d;
                if (est_a_hotel) {
                    // cas ou aucun POI visité durant la journée
                    d = instance->get_distance_Hotel_Hotel(hotel_courant, h);
                } 
                else {
                    d = instance->get_distance_Hotel_POI(h, dernier_poi);
                }
                if ((heure_courante + d) <= (sol->v_Date_Depart[jour] + duree_max)) {
                    if (d < meilleure_dist_hotel) {
                        meilleure_dist_hotel = d;
                        meilleur_hotel = h;
                    }
                }
            }
            sol->v_Id_Hotel_Intermedaire[jour] = meilleur_hotel;
            hotel_courant = meilleur_hotel;
        }
    }
    return sol;
}