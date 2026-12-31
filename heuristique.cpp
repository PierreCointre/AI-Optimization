#include "heuristique.hpp"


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

    vector<vector<bool>> peut_finir = calculer_peut_finir(instance);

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

void Two_optSwap(vector<int>& sequence_pois, int i, int j) {
    if (i < 0 || j >= sequence_pois.size()) {
        return;
    }
    while (i < j) {
            swap(sequence_pois[i], sequence_pois[j]);
            i++; j--;
    }
}

bool two_opt(Solution* sol, Instance* instance) {
    bool a_ameliore = false;
    int nb_jours = instance->get_Nombre_Jour();
    
    for (int d = 0; d < nb_jours; d++) {
        int h_dep, h_arr;
        if (d == 0) {
            h_dep = instance->get_Id_Hotel_depart();
        }
        else {
            h_dep = sol->v_Id_Hotel_Intermedaire[d - 1];
        }
        if (d == instance->get_Nombre_Jour() - 1) {
            h_arr = instance->get_Id_Hotel_Arrivee();
        }
        else {
            h_arr = sol->v_Id_Hotel_Intermedaire[d];
        }
        vector<int>& seq = sol->v_v_Sequence_Id_Par_Jour[d];
        if (seq.size() < 2) {
            continue;
        }
        float duree_actuelle = evaluer_jour(instance, d, h_dep, h_arr, seq);
        if (duree_actuelle < 0.0f) {
            continue;
        }

        for (size_t i = 0; i + 1 < seq.size(); i++) {
            for (size_t j = i + 1; j < seq.size(); j++) {
                Two_optSwap(seq, static_cast<int>(i), static_cast<int>(j));
                float nouvelle_duree = evaluer_jour(instance, d, h_dep, h_arr, seq);
                if (nouvelle_duree >= 0.0f && nouvelle_duree < duree_actuelle - 1e-4f) {
                    duree_actuelle = nouvelle_duree;
                    a_ameliore = true;
                } else {
                    Two_optSwap(seq, static_cast<int>(i), static_cast<int>(j));
                }
                
            }
        }
    }
    return a_ameliore;
}

bool insertion_gloutonne(Solution* sol, Instance* instance, vector<bool>& est_visite, float alpha, mt19937& gen) {
    bool a_insere = false;
    while (true) {
        vector<CandidatPourInsertion> candidats;
        int h_dep, h_arr;
        for (int d = 0; d < instance->get_Nombre_Jour(); d++) {
            if (d == 0) {
                h_dep = instance->get_Id_Hotel_depart();
            }
            else {
                h_dep = sol->v_Id_Hotel_Intermedaire[d - 1];
            }
            if (d == instance->get_Nombre_Jour() - 1) {
                h_arr = instance->get_Id_Hotel_Arrivee();
            }
            else {
                h_arr = sol->v_Id_Hotel_Intermedaire[d];
            }
            vector<int>& seq = sol->v_v_Sequence_Id_Par_Jour[d];
            float duree_avant = evaluer_jour(instance, d, h_dep, h_arr, seq);
            if (duree_avant < 0.0f) {
                continue;
            }
            for (int p = 0; p < instance->get_Nombre_POI(); p++) {
                if (est_visite[p]) {
                    continue;
                }
                for (size_t pos = 0; pos <= seq.size(); pos++) {
                    seq.insert(seq.begin() + pos, p);
                    float duree_apres = evaluer_jour(instance, d, h_dep, h_arr, seq);
                    seq.erase(seq.begin() + pos);
                    if (duree_apres >= 0.0f) {
                        float dt = max(0.0f, duree_apres - duree_avant);
                        float interet = instance->get_POI_Score(p) / max(1.0f, dt);
                        candidats.push_back(CandidatPourInsertion{ p, d, pos, interet });
                    }
                }
            }
        }
        if (candidats.empty()) {
            break;
        }
        float c_min = numeric_limits<float>::infinity(), c_max = -numeric_limits<float>::infinity();
        float seuil;
        for (const auto& candidat : candidats) {
            if (candidat.interet < c_min) {
                c_min = candidat.interet;
            }
            if (candidat.interet > c_max) {
                c_max = candidat.interet;
            }
        }
        if (alpha == 0) {
            seuil = c_max;
        }
        else if (alpha == 1) {
            seuil = c_min;
        }
        else {
            seuil = c_max - alpha * (c_max - c_min);
        }
        vector<CandidatPourInsertion> rcl;
        for (const auto& candidat : candidats) {
            if (candidat.interet >= seuil - 1e-6f) {
                rcl.push_back(candidat);
            }
        }
        if (rcl.empty()) {
            break;
        }
        std::uniform_int_distribution<size_t> dist(0, rcl.size() - 1);
        size_t gen_rdm = dist(gen);

        CandidatPourInsertion choisi = rcl[gen_rdm];
        auto& seq_choisie = sol->v_v_Sequence_Id_Par_Jour[choisi.jour];
        seq_choisie.insert(seq_choisie.begin() + choisi.pos, choisi.poi_id);
        est_visite[choisi.poi_id] = true;
        sol->i_valeur_fonction_objectif += instance->get_POI_Score(choisi.poi_id);
        a_insere = true;
    }
    return a_insere;
}

bool swap_1_1(Solution* sol, Instance* instance, vector<bool>& est_visite) {
    bool a_ameliore = false;
    int nb_jours = instance->get_Nombre_Jour();
    int nb_pois = instance->get_Nombre_POI();

    for (int d = 0; d < nb_jours; d++) {
        int h_dep, h_arr;
        if (d == 0) {
            h_dep = instance->get_Id_Hotel_depart();
        }
        else {
            h_dep = sol->v_Id_Hotel_Intermedaire[d - 1];
        }
        if (d == instance->get_Nombre_Jour() - 1) {
            h_arr = instance->get_Id_Hotel_Arrivee();
        }
        else {
            h_arr = sol->v_Id_Hotel_Intermedaire[d];
        }
        vector<int>& seq = sol->v_v_Sequence_Id_Par_Jour[d];
        float duree_actuelle = evaluer_jour(instance, d, h_dep, h_arr, seq);
        if (duree_actuelle < 0.0f) {
            continue;
        }

        for (size_t i = 0; i < seq.size(); i++) {
            int poi_actuel = seq[i];
            int score_actuel = instance->get_POI_Score(poi_actuel);

            for (int p = 0; p < nb_pois; p++) {
                if (est_visite[p]) {
                    continue;
                }
                int score_p = instance->get_POI_Score(p);
                if (score_p < score_actuel) {
                    continue;
                }
                seq[i] = p;
                float nouvelle_duree = evaluer_jour(instance, d, h_dep, h_arr, seq);
                if (nouvelle_duree >= 0.0f && (score_p > score_actuel || nouvelle_duree < duree_actuelle - 1e-4f)) {
                    est_visite[poi_actuel] = false;
                    est_visite[p] = true;
                    sol->i_valeur_fonction_objectif += (score_p - score_actuel);
                    poi_actuel = p;
                    score_actuel = score_p;
                    duree_actuelle = nouvelle_duree;
                    a_ameliore = true;
                }
                else {
                    seq[i] = poi_actuel;
                }
            }
        }

    }
    return a_ameliore;
}

void recherche_locale(Solution* sol, Instance* instance, mt19937& gen) {
    int nb_jours = instance->get_Nombre_Jour();
    int nb_pois = instance->get_Nombre_POI();

    vector<bool> est_visite(nb_pois, false);
    for (int d = 0; d < nb_jours; d++) {
        for (int poi_id : sol->v_v_Sequence_Id_Par_Jour[d]) {
            est_visite[poi_id] = true;
        }
    }
    bool ameliore = true;
    while (ameliore) {
        ameliore = false;

        if (two_opt(sol, instance)) {
            ameliore = true;
        }
        if (insertion_gloutonne(sol, instance, est_visite, 0.0f, gen)) {
            ameliore = true;
        }
        if (swap_1_1(sol, instance, est_visite)) {
            ameliore = true;
        }
    }
}

vector<vector<bool>> calculer_peut_finir(Instance* instance)
{
    int nb_jours = instance->get_Nombre_Jour();
    int nb_hotels = instance->get_Nombre_Hotel();
    int hotel_arrivee = instance->get_Id_Hotel_Arrivee();

    //Précalcul des hotels
    vector<vector<bool>> peut_finir(nb_jours, vector<bool>(nb_hotels, false));

    float duree_max_dernier_jour = instance->get_POI_Duree_Max_Voyage(nb_jours - 1);
    for (int h = 0; h < nb_hotels; h++) {
        if (instance->get_distance_Hotel_Hotel(h, hotel_arrivee) <= duree_max_dernier_jour) {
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

    return peut_finir;
}

Solution* construction_randomisee(Instance* instance, const vector<vector<bool>>& peut_finir, float alpha_hotel, float alpha_poi, mt19937& gen) {
    // On initialise notre solution et ensuite on extrait des données utiles
    Solution* sol = new Solution();

    int nb_jours = instance->get_Nombre_Jour();
    int nb_pois = instance->get_Nombre_POI();
    int nb_hotels = instance->get_Nombre_Hotel();

    int hotel_depart = instance->get_Id_Hotel_depart();

    // On redimensionne les vecteurs de sol
    sol->v_v_Sequence_Id_Par_Jour.resize(nb_jours);
    sol->v_Date_Depart.assign(nb_jours, 0.0f);
    if (nb_jours > 1) {
        sol->v_Id_Hotel_Intermedaire.assign(nb_jours - 1, -1);
    }
    sol->i_valeur_fonction_objectif = 0;

    int h_courant = hotel_depart;
    bool chaine_valide = true;

    // Dans cette boucle, on va récuperé les htoels candidats
    for (int j = 0; j < nb_jours - 1; j++) {
        float duree_j = instance->get_POI_Duree_Max_Voyage(j);
        float duree_lendemain = instance->get_POI_Duree_Max_Voyage(j+1);

        vector<pair<int, float>> candidats; //candidats : (hotel, potentiel)
        float min_pot = numeric_limits<float>::infinity();
        float max_pot = -min_pot;
        
        for (int h_suiv = 0; h_suiv < nb_hotels ; h_suiv++) {
            if (peut_finir[j + 1][h_suiv] && instance->get_distance_Hotel_Hotel(h_courant, h_suiv) <= duree_j) {
                float score_alentours = 0.0f;
                for (int p = 0; p < nb_pois; p++) {
                    if (instance->get_distance_Hotel_POI(h_suiv, p) <= duree_lendemain * 0.5f) {
                        score_alentours += instance->get_POI_Score(p);
                    }
                }
                float potentiel = score_alentours - 0.1f * instance->get_distance_Hotel_Hotel(h_courant, h_suiv);

                candidats.push_back({h_suiv, potentiel});
                if (potentiel < min_pot) {
                    min_pot = potentiel; 
                }
                if (potentiel > max_pot) {
                    max_pot = potentiel; 
                }
            }
        }
        if (candidats.empty()) {
            chaine_valide = false;
            break;
        }
        float seuil_RCL = max_pot - alpha_hotel * (max_pot - min_pot);
        vector<int> RCL;
        for (const auto& candidat : candidats) {
            if (candidat.second >= seuil_RCL - 1e-6f) {
                RCL.push_back(candidat.first);
            }
        }
        uniform_int_distribution<size_t> dist(0, RCL.size() - 1);
        int h_choisi = RCL[dist(gen)];
        sol->v_Id_Hotel_Intermedaire[j] = h_choisi;
        h_courant = h_choisi;
    }
    if (chaine_valide) {
        vector<bool> est_visite(nb_pois, false);
        insertion_gloutonne(sol, instance, est_visite, alpha_poi, gen);
    }
    return sol;
}

Solution* Resoudre_GRASP(Instance* instance, double temps_limite_sec) {
    auto debut = chrono::steady_clock::now();
    auto peut_finir = calculer_peut_finir(instance);


    mt19937 gen(67);
    Solution* meilleure_sol = construction_randomisee(instance, peut_finir, 0.0f, 0.0f, gen);
    recherche_locale(meilleure_sol, instance, gen);

    vector<float> alphas_hotel = {0.25f, 0.5f, 0.8f, 1.0f};
    vector<float> alphas_poi = {0.1f, 0.25f, 0.4f};
    uniform_int_distribution<size_t> dist_alpha_hotel(0, alphas_hotel.size() - 1);
    uniform_int_distribution<size_t> dist_alpha_poi(0, alphas_poi.size() - 1);

    int nb_iter = 1;  
    int iter_meilleure = 1;

    while (true) {
        double ecoule = chrono::duration<double>(chrono::steady_clock::now() - debut).count();
        if (ecoule >= temps_limite_sec) {
            break;
        }
        float alpha_hotel = alphas_hotel[dist_alpha_hotel(gen)];
        float alpha_poi = alphas_poi[dist_alpha_poi(gen)];
        Solution* candidate = construction_randomisee(instance, peut_finir, alpha_hotel, alpha_poi, gen);
        recherche_locale(candidate, instance, gen);
        nb_iter++;
        if (candidate->i_valeur_fonction_objectif > meilleure_sol->i_valeur_fonction_objectif) {
            delete meilleure_sol;
            meilleure_sol = candidate;
            iter_meilleure = nb_iter;
        } else {
            delete candidate;
        }
    }
    std::cout << "  -> Itérations GRASP : " << nb_iter << " (meilleure à #" << iter_meilleure << ")" << endl;
    return meilleure_sol;
}