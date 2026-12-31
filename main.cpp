#define CHEMIN_DOSSIER_DONNEES "./Data/"
#define NOM_FICHIER_LISTE_FICHIER_DONNEES "data.txt"
#define NOM_FICHIER_LISTE_SORTIE "sortie.txt"

#include <iostream>
#include <fstream>
#include <chrono>
#include <algorithm>
#include <map>
#include <iomanip>
#include "Instance.hpp"
#include "Solution.hpp"
#include "heuristique.hpp"
#include "Ils.hpp"

using namespace std;

int Resolution(Instance * instance);

int main(int argc, const char * argv[])
{ 
    map<string, int> solutions_optimales = {
        {"Inst1", 816},   {"Inst2", 900},   {"Inst3", 1062},
        {"Inst4", 1062},  {"Inst5", 1116},  {"Inst6", 1236},
        {"Inst7", 1236},  {"Inst8", 1236},  {"Inst9", 1284},
        {"Inst10", 1284}, {"Inst11", 1284}, {"Inst12", 1670},
        {"Inst13", 173},  {"Inst14", 241},  {"Inst15", 367},
        {"Inst16", 412},  {"Inst17", 412},  {"Inst18", 504},
        {"Inst19", 504},  {"Inst20", 504},  {"Inst21", 590},
        {"Inst22", 1114}, {"Inst23", 1164}, {"Inst24", 1234},
        {"Inst25", 1234}, {"Inst26", 1261}, {"Inst27", 1306}
    };

    try
    {
        string s_tmp;
        string s_chemin = CHEMIN_DOSSIER_DONNEES;
        s_chemin.append(NOM_FICHIER_LISTE_FICHIER_DONNEES);
        
        ifstream fichier(s_chemin.c_str(), std::ios::in);
        std::ofstream fichier_Sortie_Resume;
        s_chemin = CHEMIN_DOSSIER_DONNEES;
        s_chemin.append(NOM_FICHIER_LISTE_SORTIE);
        ofstream fichier_Sortie(s_chemin.c_str(), std::ios::out | std::ios::trunc);

        if(fichier)
        {
            if(fichier_Sortie)
            {
                fichier_Sortie << "Fichier donnees\tTps de resolution\tScore obtenu\tSolution optimale\tGap (%)" << endl;
                getline(fichier, s_tmp);
                while(s_tmp != "")
                {
                    Instance * instance = new Instance();
                    chrono::time_point<chrono::system_clock> chrono_start, chrono_end;
                    chrono::duration<double> elapsed;
                    int i_best_solution_score = 0;

                    s_tmp.erase(remove(s_tmp.begin(), s_tmp.end(), '\r'), s_tmp.end());
                    s_tmp.erase(remove(s_tmp.begin(), s_tmp.end(), '\n'), s_tmp.end());

                    s_chemin = CHEMIN_DOSSIER_DONNEES;
                    cout << "Résolution de " << s_tmp << endl;
                    s_chemin.append(s_tmp);
                    
                    instance->chargement_Instance(s_chemin);
                    chrono_start = chrono::system_clock::now();
                    i_best_solution_score = Resolution(instance);
                    chrono_end = chrono::system_clock::now();
                    elapsed = chrono_end - chrono_start;

                    string nom_inst = s_tmp;
                    size_t pos_slash = nom_inst.find_last_of("/\\");
                    if (pos_slash != string::npos) nom_inst = nom_inst.substr(pos_slash + 1);
                    size_t pos_point = nom_inst.find_last_of('.');
                    if (pos_point != string::npos) nom_inst = nom_inst.substr(0, pos_point);

                    cout << "Fin de résolution de " << s_tmp << endl;
                    cout << "  -> Score obtenu      : " << i_best_solution_score << endl;

                    if (solutions_optimales.count(nom_inst)) {
                        int opt = solutions_optimales[nom_inst];
                        double gap = (opt > 0) ? (100.0 * (opt - i_best_solution_score) / opt) : 0.0;
                        cout << "  -> Solution optimale : " << opt << endl;
                        cout << "  -> Écart (Gap)       : " << fixed << setprecision(2) << gap << " %" << endl;
                        fichier_Sortie << s_chemin << "\t" << defaultfloat << elapsed.count() << "\t" << i_best_solution_score << "\t" << opt << "\t" << fixed << setprecision(2) << gap << "%" << endl;
                    } else {
                        cout << "  -> Solution optimale : Inconnue" << endl;
                        fichier_Sortie << s_chemin << "\t" << defaultfloat << elapsed.count() << "\t" << i_best_solution_score << "\tN/A\tN/A" << endl;
                    }
                    cout << "  -> Temps             : " << defaultfloat << elapsed.count() << " s" << endl;
                    cout << "--------------------------------------------------" << endl;

                    s_tmp = "";
                    getline(fichier, s_tmp);
                    delete instance;
                }
                fichier_Sortie.close();
            }
            else
            {
                cout << " Erreur lecture des données : chemin vers la sortie non valide. " << endl;
            }
            fichier.close();
        }
        else
        {
            cout << " Erreur lecture des données : chemin listant l'ensemble des données non valide. " << endl;
        }
    }
    
    catch(string err)
    {
        cout << "Erreur fatale : " << endl;
        cout << err << endl;
    }
    return 0;
}

<<<<<<< HEAD
int Resolution(Instance* instance)
{
    Solution* uneSolution = Resoudre_ILS(instance); // au lieu de Resoudre_Heuristique(instance)
=======
int Resolution(Instance* instance) {
    Solution* uneSolution = Resoudre_GRASP(instance, 60.0);
>>>>>>> e80b4fdb2ff4f4dbc89014900266c546caa1fd8e

    uneSolution->Verification_Solution(instance);

    int i_val_Retour_Fct_obj = uneSolution->i_valeur_fonction_objectif;
    delete uneSolution;
    return i_val_Retour_Fct_obj;
}