#include "reglages.hpp"
#include "console.hpp"

#include <fstream>

bool Reglages::charger(const std::string& chemin) {
    std::ifstream fichier(chemin);
    if (!fichier) return false;

    std::string ligne;
    while (std::getline(fichier, ligne)) {
        auto egal = ligne.find('=');
        if (egal == std::string::npos) continue;

        std::string cle = ligne.substr(0, egal);
        std::string valeur = ligne.substr(egal + 1);

        try {
            if (cle == "conducteur") conducteur = valeur;
            else if (cle == "pause_max_minutes") pauseMaxMinutes = std::stoi(valeur);
            else if (cle == "seuil_attention") seuilAttention = std::stoi(valeur);
            else if (cle == "seuil_pause") seuilPause = std::stoi(valeur);
        } catch (...) {
            // valeur illisible : on garde celle par défaut
        }
    }
    return true;
}

bool Reglages::sauvegarder(const std::string& chemin) const {
    std::ofstream fichier(chemin);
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
            "2. Pause max sans arrêt ... " + std::to_string(pauseMaxMinutes) + " min",
            "3. Seuil « Attention » .... " + std::to_string(seuilAttention),
            "4. Seuil « Pause » ........ " + std::to_string(seuilPause),
            "",
            Console::couleur(Couleur::Gris) + "0. Retour au menu" + Console::reset()
        }, 42);

        switch (Console::lireEntier("\nVotre choix : ", 0, 4)) {
            case 1: {
                std::string nom = Console::lireLigne("Nouveau nom : ");
                if (!nom.empty()) conducteur = nom;
                break;
            }
            case 2:
                pauseMaxMinutes = Console::lireEntier("Pause max (30 à 240 min) : ", 30, 240);
                break;
            case 3:
                seuilAttention = Console::lireEntier(
                    "Seuil Attention (" + std::to_string(seuilPause + 1) + " à 95) : ", seuilPause + 1, 95);
                break;
            case 4:
                seuilPause = Console::lireEntier(
                    "Seuil Pause (5 à " + std::to_string(seuilAttention - 1) + ") : ", 5, seuilAttention - 1);
                break;
            default:
                return;
        }
    }
}
