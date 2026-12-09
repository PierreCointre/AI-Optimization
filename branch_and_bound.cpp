#include "branch_and_bound.hpp"

void BranchAndBound::explorer(int jour, int lieu_id, TypeLieu type_actuel, float heure_actuelle, int score_actuel) {
	int score_max_restant = 0;
	int temps_restant = 0;

	for (size_t cpt = 0; cpt < poi_visite.size(); cpt++) {
		if (!poi_visite[cpt]) {
			score_max_restant += inst.get_POI_Score(cpt);
		}
	}
	if (score_actuel + score_max_restant <= meilleur_score) {
		return;
	}

	if (jour == inst.get_Nombre_Jour()) {
		if (score_actuel > meilleur_score) {
			meilleur_score = score_actuel;
			meilleur_itineraire = itineraire_actuel;
		}
		return;
	}

	for (size_t cpt = 0; cpt < poi_visite.size(); cpt++) {
		if (!poi_visite[cpt]) {
			float dist = 0.0f;
			if (type_actuel == TypeLieu::POI) {
				dist = inst.get_distance_POI_POI(lieu_id, cpt);
			}
			else if (type_actuel == TypeLieu::HOTEL) {
				dist = inst.get_distance_Hotel_POI(lieu_id, cpt);
			}

			float arrivee = heure_actuelle + dist;
			if (arrivee < inst.get_POI_Heure_ouverture(cpt)) {
				arrivee = inst.get_POI_Heure_ouverture(cpt);
			}

			if (arrivee <= inst.get_POI_Heure_fermeture(cpt)) {
				bool peut_rentrer = false;

				if (jour == inst.get_Nombre_Jour() - 1) {
					int hotel_fin = inst.get_Id_Hotel_Arrivee();
					if (arrivee + inst.get_distance_Hotel_POI(hotel_fin, cpt) <= inst.get_POI_Duree_Max_Voyage(jour)) {
						peut_rentrer = true;
					}
				}
				else {
					for (int h = 0; h < inst.get_Nombre_Hotel(); h++) {
						if (arrivee + inst.get_distance_Hotel_POI(h, cpt) <= inst.get_POI_Duree_Max_Voyage(jour)) {
							peut_rentrer = true;
							break;
						}
					}
				}

				if (peut_rentrer) {
					poi_visite[cpt] = true;
					itineraire_actuel[jour].push_back({ TypeLieu::POI, static_cast<int>(cpt) });

					explorer(jour, cpt, TypeLieu::POI, arrivee, score_actuel + inst.get_POI_Score(cpt));

					itineraire_actuel[jour].pop_back();
					poi_visite[cpt] = false;
				}
			}
		}
	}
	
	// --- ÉTAPE 4 : Clôturer la journée en rentrant à un hôtel ---
	vector<int> liste_hotel;
	if (jour == inst.get_Nombre_Jour() - 1) {
		liste_hotel.push_back(inst.get_Id_Hotel_Arrivee());
	}
	else {
		for (int h = 0; h < inst.get_Nombre_Hotel(); h++) {
			liste_hotel.push_back(h);
		}
	}

	for (int hotel_id : liste_hotel) {
		float dist = 0.0f;
		if (type_actuel == TypeLieu::POI) {
			dist = inst.get_distance_Hotel_POI(hotel_id, lieu_id);
		}
		else {
			dist = inst.get_distance_Hotel_Hotel(lieu_id, hotel_id);
		}

		if (heure_actuelle + dist <= inst.get_POI_Duree_Max_Voyage(jour)) {
			itineraire_actuel[jour].push_back({ TypeLieu::HOTEL, hotel_id });

			if (jour + 1 < inst.get_Nombre_Jour()) {
				itineraire_actuel[jour + 1].push_back({ TypeLieu::HOTEL, hotel_id });
			}

			explorer(jour + 1, hotel_id, TypeLieu::HOTEL, 0.0f, score_actuel);

			if (jour + 1 < inst.get_Nombre_Jour()) {
				itineraire_actuel[jour + 1].pop_back();
			}
			itineraire_actuel[jour].pop_back();
		}
	}
			
}
