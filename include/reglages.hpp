#pragma once

#include <string>

class Reglages {
public:
    std::string conducteur = "Martinez";
    int pauseMaxMinutes = 120;
    int seuilAttention = 70;
    int seuilPause = 40;

    bool charger(const std::string& chemin);
    bool sauvegarder(const std::string& chemin) const;
    void modifier();
};
