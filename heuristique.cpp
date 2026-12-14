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
    int hotel_depart = instance->get_Id_Hotel_depart();
    int hotel_arrivee = instance->get_Id_Hotel_Arrivee();

    // vecteur de suivi des POIs déjà visités
    std::vector<bool> pois_visite(nb_pois, false);

    // Dimensionnement des structures
    sol->v_v_Sequence_Id_Par_Jour.resize(nb_jours);
    sol->v_Date_Depart.resize(nb_jours);
    if (nb_jours > 1) {
        sol->v_Id_Hotel_Intermedaire.resize(nb_jours - 1);
    }
    sol->i_valeur_fonction_objectif = 0;

    //Précalcul des hotels
    vector<vector<bool>> peut_finir(nb_jours, vector<bool>(nb_hotels, false));

    float duree_max_dernier_jour = instance->get_POI_Duree_Max_Voyage(nb_jours - 1);
    for (int h = 0; h < nb_hotels; h++) {
        if (instance->get_distance_Hotel_Hotel(h, instance->get_Id_Hotel_Arrivee()) <= duree_max_dernier_jour) {
            peut_finir[nb_jours - 1][h] = true;
        }
    }

    for (int j = nb_jours - 2; j >= 0; j--) {
        float duree_j = instance->get_POI_Duree_Max_Voyage(j);
        for (int h = 0; h < nb_hotels; h++) {
            for (int h_suiv = 0; h_suiv < nb_hotels; h_suiv++) {
                if (peut_finir[j + 1][h_suiv] && instance->get_distance_Hotel_Hotel(h, h_suiv) <= duree_j) {
                    peut_finir[j][h] = true;
                    break;
                }
            }
        }
    }

    int h_courant = hotel_depart;
    for (int j = 0; j < nb_jours - 1; j++) {
        float duree_j = instance->get_POI_Duree_Max_Voyage(j);
        float duree_lendemain = instance->get_POI_Duree_Max_Voyage(j + 1);
        int meilleur_h = -1;
        float meilleur_potentiel = -1.0f;

        for (int h_suiv = 0; h_suiv < nb_hotels; h_suiv++) {
            if (peut_finir[j + 1][h_suiv] && instance->get_distance_Hotel_Hotel(h_courant, h_suiv) <= duree_j) {
                // On évalue la richesse en POIs accessibles depuis h_suiv le lendemain
                float score_alentours = 0.0f;
                for (int p = 0; p < nb_pois; p++) {
                    float dist_p = instance->get_distance_Hotel_POI(h_suiv, p);
                    if (dist_p <= duree_lendemain * 0.5f) {
                        score_alentours += instance->get_POI_Score(p);
                    }
                }
                // Léger malus de distance pour éviter les allers-retours inutiles
                float potentiel = score_alentours - 0.1f * instance->get_distance_Hotel_Hotel(h_courant, h_suiv);

                if (potentiel > meilleur_potentiel) {
                    meilleur_potentiel = potentiel;
                    meilleur_h = h_suiv;
                }
            }
        }
        sol->v_Id_Hotel_Intermedaire[j] = meilleur_h;
        h_courant = meilleur_h;
    }

    int hotel_depart_jour = hotel_depart;

    for (int jour = 0; jour < nb_jours; jour++) {
        // L'hôtel cible du soir est déjà connu et validé
        int hotel_cible_jour = (jour == nb_jours - 1) ? hotel_arrivee : sol->v_Id_Hotel_Intermedaire[jour];

        // Sécurité au cas où l'instance est mathématiquement infaisable
        if (hotel_cible_jour == -1) {
            break;
        }

        sol->v_Date_Depart[jour] = 0.0f;
        float heure_courante = sol->v_Date_Depart[jour];
        float duree_max = instance->get_POI_Duree_Max_Voyage(jour);

        bool est_a_hotel = true;
        int dernier_poi = -1;

        while (true) {
            int meilleur_poi = -1;
            float meilleure_dist = numeric_limits<float>::infinity();
            float meilleure_heure_arrivee = 0.0f;

            for (int p = 0; p < nb_pois; p++) {
                if (pois_visite[p]) continue;

                float dist_aller = est_a_hotel
                    ? instance->get_distance_Hotel_POI(hotel_depart_jour, p)
                    : instance->get_distance_POI_POI(dernier_poi, p);

                float heure_arrivee = max(heure_courante + dist_aller, instance->get_POI_Heure_ouverture(p));

                if (heure_arrivee > instance->get_POI_Heure_fermeture(p)) {
                    continue;
                }

                // Retour obligatoire vers l'hôtel cible pré-sélectionné pour ce jour
                float dist_retour = instance->get_distance_Hotel_POI(hotel_cible_jour, p);

                if ((heure_arrivee + dist_retour) <= (sol->v_Date_Depart[jour] + duree_max)) {
                    if (dist_aller < meilleure_dist) {
                        meilleure_dist = dist_aller;
                        meilleur_poi = p;
                        meilleure_heure_arrivee = heure_arrivee;
                    }
                }
            }

            if (meilleur_poi == -1) {
                break;
            }

            sol->v_v_Sequence_Id_Par_Jour[jour].push_back(meilleur_poi);
            pois_visite[meilleur_poi] = true;
            heure_courante = meilleure_heure_arrivee;
            dernier_poi = meilleur_poi;
            est_a_hotel = false;
            sol->i_valeur_fonction_objectif += instance->get_POI_Score(meilleur_poi);
        }

        hotel_depart_jour = hotel_cible_jour;
    }

    return sol;
}


/*
* Fonction pour évaluer chaque jour.
*/
float evaluer_jour(Instance* instance, int d, int hotel_depart, int hotel_arrivee, vector<int>& sequence_pois) {
    float heure = 0.0f;
    float duree_max = instance->get_POI_Duree_Max_Voyage(d);

    // On vérifie que si on ne visite rien, la distance entre hotel_depart et hotel_arrivee est faisable.
    if (sequence_pois.empty()) {
        float dist_hotels = instance->get_distance_Hotel_Hotel(hotel_depart, hotel_arrivee);
        if (dist_hotels <= duree_max) {
            return dist_hotels;
        }
        else {
            return -1.0f;
        }
    }
    // Boucle pour parcourir notre sequence de PoIs
    for (size_t idx = 0; idx < sequence_pois.size(); idx++) {
        int poi_id = sequence_pois[idx];

        // Si c'est le premier PoI, on vient de hotel_depart, sinon on vient d'un autre PoI
        //On prend le max pour prendre en compte l'heure d'ouverture.
        if (idx == 0) {
            heure = max(heure + instance->get_distance_Hotel_POI(hotel_depart, poi_id), instance->get_POI_Heure_ouverture(poi_id));
        }
        else {
            heure = max(heure + instance->get_distance_POI_POI(sequence_pois[idx - 1], poi_id), instance->get_POI_Heure_ouverture(poi_id));
        }

        // Pour chaque PoI, si on dépasse l'heure de fermeture, c'es timpossible comme séquence
        if (heure > instance->get_POI_Heure_fermeture(poi_id)) {
            return -1.0f;
        }
    }

    // On inclut le temps pour rentrer à hotel_arrivee
    heure += instance->get_distance_Hotel_POI(hotel_arrivee, sequence_pois.back());

    // On vérifie si notre sequence dépasse pas le temps max de la journée
    if (heure > duree_max) {
        return -1.0f;
    }
    return heure;
}