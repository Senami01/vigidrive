#pragma once

#include "reglages.hpp"

#include <string>

enum class Niveau { Vigilant, Attention, Pause };

class ScoreVigilance {
public:
    explicit ScoreVigilance(const Reglages& reglages);

    int calculer(int minutesSansPause, int ecarts15min, int reactionMs, int heure) const;
    Niveau niveau(int score) const;

    static std::string libelle(Niveau n);
    static std::string message(Niveau n);

private:
    const Reglages& reglages;
};
