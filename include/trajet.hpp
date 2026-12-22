#pragma once

#include "base.hpp"
#include "reaction.hpp"
#include "reglages.hpp"
#include "score.hpp"
#include "simulateur.hpp"

#include <ctime>
#include <deque>
#include <string>

class SessionTrajet {
public:
    SessionTrajet(Base& base, const Reglages& reglages);

    void lancer(int dureeMinutes);

private:
    Base& base;
    const Reglages& reglages;
    Trajet trajet;
    Simulateur simulateur;
    ScoreVigilance score;
    TestReactionClavier testReaction;

    std::time_t horloge = 0;
    int minutesConduite = 0;
    int minutesSansPause = 0;
    std::deque<bool> ecartsRecents;
    int dernierTempsReactionMs = 0;
    bool alerteAttentionDonnee = false;
    bool alertePauseDonnee = false;
    bool pauseDemandee = false;
    int prochaineProposition = 0;

    // Pour le bilan de fin de trajet
    int sommeScores = 0;
    int scoreMin = 100;
    int nbAlertes = 0;
    int nbPauses = 0;

    void minuteSuivante();
    void mesurerReaction();
    void verifierAlertes(int valeur);
    void proposerPause();
    void alerter(const std::string& niveau, const std::string& message);
    void afficherTableau(int valeur) const;
    void afficherBilan() const;
    int ecarts15min() const;
};
