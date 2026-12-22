#pragma once

#include <optional>
#include <string>

// Une structure par table SQLite

struct Trajet {
    int id = 0;
    std::string conducteur;
    std::string dateDebut;
    std::string dateFin;
    double distanceKm = 0;
    bool synchronise = false;
};

struct Mesure {
    int id = 0;
    int trajetId = 0;
    std::string horodatage;
    int minutesConduite = 0;
    int ecartsVoie = 0;
    int score = 100;
};

struct TestReaction {
    int id = 0;
    std::optional<int> trajetId;
    std::string horodatage;
    int tempsMs = 0;
};

struct Alerte {
    int id = 0;
    int trajetId = 0;
    std::string horodatage;
    std::string niveau;
    std::string message;
};

// Résumé d'un trajet pour l'historique
struct ResumeTrajet {
    int id = 0;
    std::string dateDebut;
    int dureeMinutes = 0;
    double distanceKm = 0;
    int scoreMoyen = 0;
    int scoreMin = 0;
    int nbPauses = 0;
};
