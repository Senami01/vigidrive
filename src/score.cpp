#include "score.hpp"

#include <algorithm>

using namespace std;

ScoreVigilance::ScoreVigilance(const Reglages& reglages) : reglages(reglages) {}

// Règle simplifiée du cahier des charges, pas une méthode médicale
int ScoreVigilance::calculer(int minutesSansPause, int ecarts15min, int reactionMs, int heure) const {
    int score = 100;
    score -= 10 * (minutesSansPause / 30);
    score -= 5 * ecarts15min;
    if (reactionMs > 600) score -= 10;
    if (heure >= 22 || heure < 6) score -= 10;
    return clamp(score, 0, 100);
}

Niveau ScoreVigilance::niveau(int score) const {
    if (score >= reglages.seuilAttention) return Niveau::Vigilant;
    if (score >= reglages.seuilPause) return Niveau::Attention;
    return Niveau::Pause;
}

string ScoreVigilance::libelle(Niveau n) {
    switch (n) {
        case Niveau::Vigilant:  return "Vigilant";
        case Niveau::Attention: return "Attention";
        default:                return "Pause conseillée";
    }
}

string ScoreVigilance::message(Niveau n) {
    switch (n) {
        case Niveau::Vigilant:  return "Tout va bien";
        case Niveau::Attention: return "Votre vigilance baisse";
        default:                return "Arrêtez-vous dès que possible";
    }
}
