#include "reglages.hpp"
#include "console.hpp"

#include <fstream>

using namespace std;

bool Reglages::charger(const string& chemin) {
    ifstream fichier(chemin);
    if (!fichier) return false;

    string ligne;
    while (getline(fichier, ligne)) {
        auto egal = ligne.find('=');
        if (egal == string::npos) continue;

        string cle = ligne.substr(0, egal);
        string valeur = ligne.substr(egal + 1);

        try {
            if (cle == "conducteur") conducteur = valeur;
            else if (cle == "pause_max_minutes") pauseMaxMinutes = stoi(valeur);
            else if (cle == "seuil_attention") seuilAttention = stoi(valeur);
            else if (cle == "seuil_pause") seuilPause = stoi(valeur);
        } catch (...) {
            // valeur illisible : on garde celle par défaut
        }
    }
    return true;
}

bool Reglages::sauvegarder(const string& chemin) const {
    ofstream fichier(chemin);
    if (!fichier) return false;

    fichier << "conducteur=" << conducteur << "\n"
            << "pause_max_minutes=" << pauseMaxMinutes << "\n"
            << "seuil_attention=" << seuilAttention << "\n"
            << "seuil_pause=" << seuilPause << "\n";
    return true;
}

void Reglages::modifier() {
    while (true) {
        Console::effacer();
        Console::cadre("RÉGLAGES", {
            "1. Nom du conducteur ...... " + conducteur,
            "2. Pause max sans arrêt ... " + to_string(pauseMaxMinutes) + " min",
            "3. Seuil « Attention » .... " + to_string(seuilAttention),
            "4. Seuil « Pause » ........ " + to_string(seuilPause),
            "",
            Console::couleur(Couleur::Gris) + "0. Retour au menu" + Console::reset()
        }, 42);

        switch (Console::lireEntier("\nVotre choix : ", 0, 4)) {
            case 1: {
                string nom = Console::lireLigne("Nouveau nom : ");
                if (!nom.empty()) conducteur = nom;
                break;
            }
            case 2:
                pauseMaxMinutes = Console::lireEntier("Pause max (30 à 240 min) : ", 30, 240);
                break;
            case 3:
                seuilAttention = Console::lireEntier(
                    "Seuil Attention (" + to_string(seuilPause + 1) + " à 95) : ", seuilPause + 1, 95);
                break;
            case 4:
                seuilPause = Console::lireEntier(
                    "Seuil Pause (5 à " + to_string(seuilAttention - 1) + ") : ", 5, seuilAttention - 1);
                break;
            default:
                return;
        }
    }
}
