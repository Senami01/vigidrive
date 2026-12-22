#include "trajet.hpp"
#include "console.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <iostream>
#include <sstream>

using namespace std;

namespace {

const int MINUTE_SIMULEE_MS = 250;
const int DUREE_PAUSE_MIN = 15;
const int FENETRE_ECARTS_MIN = 15;
const int INTERVALLE_TEST_MIN = 30;

// 112 -> "01:52"
string horaire(int minutes) {
    char texte[16];
    snprintf(texte, sizeof texte, "%02d:%02d", minutes / 60, minutes % 60);
    return texte;
}

// 112 -> "1 h 52"
string duree(int minutes) {
    char texte[16];
    snprintf(texte, sizeof texte, "%d h %02d", minutes / 60, minutes % 60);
    return texte;
}

int heureDe(time_t t) {
    tm date{};
    localtime_r(&t, &date);
    return date.tm_hour;
}

Couleur couleurDe(Niveau n) {
    switch (n) {
        case Niveau::Vigilant:  return Couleur::Vert;
        case Niveau::Attention: return Couleur::Jaune;
        default:                return Couleur::Rouge;
    }
}

// toupper ne connaît pas les accents UTF-8, on traite le é à part
string enMajuscules(string texte) {
    for (auto& c : texte) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    for (size_t pos = texte.find("é"); pos != string::npos; pos = texte.find("é", pos))
        texte.replace(pos, 2, "É");
    return texte;
}

}

SessionTrajet::SessionTrajet(Base& base, const Reglages& reglages)
    : base(base), reglages(reglages), score(reglages) {}

void SessionTrajet::lancer(int dureeMinutes) {
    horloge = time(nullptr);
    trajet.conducteur = reglages.conducteur;
    trajet.dateDebut = Base::horodatage(horloge);
    trajet.id = base.ajouterTrajet(trajet);

    if (trajet.id == 0) {
        cout << Console::couleur(Couleur::Rouge) << "Impossible d'enregistrer le trajet dans la base."
             << Console::reset() << "\n";
        return;
    }

    Console::effacer();
    while (minutesConduite < dureeMinutes) minuteSuivante();

    trajet.dateFin = Base::horodatage(horloge);
    base.terminerTrajet(trajet);
    afficherBilan();
}

void SessionTrajet::minuteSuivante() {
    LectureCapteurs lecture = simulateur.lireCapteurs(minutesSansPause);

    horloge += 60;
    ++minutesConduite;
    ++minutesSansPause;
    trajet.distanceKm += lecture.vitesseKmh / 60.0;

    ecartsRecents.push_back(Simulateur::estUnEcart(lecture));
    if (static_cast<int>(ecartsRecents.size()) > FENETRE_ECARTS_MIN) ecartsRecents.pop_front();

    if (minutesConduite % INTERVALLE_TEST_MIN == 0) mesurerReaction();

    int valeur = score.calculer(minutesSansPause, ecarts15min(), dernierTempsReactionMs, heureDe(horloge));
    base.ajouterMesure({0, trajet.id, Base::horodatage(horloge), minutesConduite, ecarts15min(), valeur});

    sommeScores += valeur;
    scoreMin = min(scoreMin, valeur);

    verifierAlertes(valeur);
    afficherTableau(valeur);

    if (pauseDemandee) proposerPause();
    else Console::attendre(MINUTE_SIMULEE_MS);
}

// Le trajet s'arrête le temps d'un vrai test au clavier
void SessionTrajet::mesurerReaction() {
    int tempsMs = testReaction.lancer();
    if (tempsMs <= 0) return;

    dernierTempsReactionMs = tempsMs;
    base.ajouterTestReaction({0, trajet.id, Base::horodatage(horloge), tempsMs});

    cout << "\n  Votre temps : " << Console::gras() << Console::secondes(tempsMs) << Console::reset() << "   "
         << TestReactionClavier::appreciation(tempsMs) << "\n" << flush;
    Console::attendre(1500);

    if (tempsMs > 600) alerter("attention", "Réaction lente (" + Console::secondes(tempsMs) + ")");
    Console::effacer();
}

// Chaque alerte n'est enregistrée qu'une fois, jusqu'à la prochaine pause
void SessionTrajet::verifierAlertes(int valeur) {
    Niveau niveau = score.niveau(valeur);

    if (niveau == Niveau::Attention && !alerteAttentionDonnee) {
        alerter("attention", ScoreVigilance::message(niveau));
        alerteAttentionDonnee = true;
    }
    if (niveau == Niveau::Pause && !alertePauseDonnee) {
        alerter("pause", ScoreVigilance::message(niveau));
        alertePauseDonnee = true;
    }

    if (minutesSansPause == reglages.pauseMaxMinutes)
        alerter("pause", "Conduite de plus de " + duree(reglages.pauseMaxMinutes) + " sans pause");

    bool besoinDePause = niveau == Niveau::Pause || minutesSansPause >= reglages.pauseMaxMinutes;
    if (besoinDePause && minutesConduite >= prochaineProposition) pauseDemandee = true;
}

void SessionTrajet::proposerPause() {
    pauseDemandee = false;

    string reponse = Console::lireLigne("\n " + Console::couleur(Couleur::Rouge) + Console::gras()
        + "Prendre une pause de 15 minutes ? (o/n) : " + Console::reset());

    if (!reponse.empty() && (reponse[0] == 'o' || reponse[0] == 'O')) {
        alerter("pause_prise", "Pause de 15 min prise");
        ++nbPauses;

        cout << Console::couleur(Couleur::Vert) << "  Pause en cours " << flush;
        for (int i = 0; i < DUREE_PAUSE_MIN; ++i) {
            cout << "·" << flush;
            Console::attendre(120);
        }
        cout << Console::reset();

        horloge += DUREE_PAUSE_MIN * 60;
        minutesSansPause = 0;
        ecartsRecents.clear();
        alerteAttentionDonnee = false;
        alertePauseDonnee = false;
        prochaineProposition = 0;
    } else {
        alerter("pause_ignoree", "Pause ignorée");
        prochaineProposition = minutesConduite + DUREE_PAUSE_MIN;
    }

    Console::effacer();
}

void SessionTrajet::alerter(const string& niveau, const string& message) {
    base.ajouterAlerte({0, trajet.id, Base::horodatage(horloge), niveau, message});
    ++nbAlertes;
}

void SessionTrajet::afficherTableau(int valeur) const {
    Niveau niveau = score.niveau(valeur);
    const string teinte = Console::couleur(couleurDe(niveau));
    const string gris = Console::couleur(Couleur::Gris);
    const string reset = Console::reset();
    const string finLigne = "\033[K\n";
    const string trait = gris + Console::repeter("─", 50) + reset + finLigne;
    const int colonne = 20;
    int ecarts = ecarts15min();

    ostringstream ecran;
    ecran << "\033[H"
          << Console::gras() << "TRAJET n°" << trajet.id << reset << "   "
          << gris << "conduite " << horaire(minutesConduite) << "   "
          << static_cast<int>(trajet.distanceKm) << " km" << reset << finLigne
          << trait;

    ecran << " " << Console::completer("Score de vigilance", colonne)
          << teinte << Console::barre(valeur, 100, 16) << reset << "  "
          << Console::gras() << valeur << " / 100" << reset << finLigne;

    ecran << " " << Console::completer("Écarts de voie", colonne)
          << (ecarts > 0 ? Console::couleur(Couleur::Jaune) : "") << ecarts << " sur les 15 dernières min"
          << reset << finLigne;

    ecran << " " << Console::completer("Temps de réaction", colonne);
    if (dernierTempsReactionMs > 0)
        ecran << (dernierTempsReactionMs > 600 ? Console::couleur(Couleur::Jaune) : "")
              << Console::secondes(dernierTempsReactionMs) << reset << gris << "  (normal ≈ 0,45 s)" << reset;
    else
        ecran << gris << "test toutes les 30 min" << reset;
    ecran << finLigne;

    ecran << " " << Console::completer("Temps sans pause", colonne) << duree(minutesSansPause) << finLigne
          << trait;

    ecran << " " << teinte << Console::gras() << enMajuscules(ScoreVigilance::libelle(niveau)) << reset
          << teinte << " : " << ScoreVigilance::message(niveau) << "." << reset << finLigne;

    int restant = reglages.pauseMaxMinutes - minutesSansPause;
    if (restant > 0 && restant <= DUREE_PAUSE_MIN)
        ecran << " " << Console::couleur(Couleur::Rouge) << "Pause conseillée dans " << restant << (restant > 1 ? " minutes." : " minute.")
              << reset << finLigne;
    else if (restant <= 0)
        ecran << " " << Console::couleur(Couleur::Rouge) << "Plus de " << duree(reglages.pauseMaxMinutes)
              << " sans pause." << reset << finLigne;
    else
        ecran << finLigne;

    ecran << "\033[J";
    cout << ecran.str() << flush;
}

void SessionTrajet::afficherBilan() const {
    int scoreMoyen = minutesConduite > 0 ? sommeScores / minutesConduite : 0;

    Console::effacer();
    Console::cadre("TRAJET n°" + to_string(trajet.id) + " TERMINÉ", {
        "Durée de conduite ... " + horaire(minutesConduite),
        "Distance ............ " + to_string(static_cast<int>(trajet.distanceKm)) + " km",
        "Score moyen ......... " + to_string(scoreMoyen) + " / 100",
        "Score le plus bas ... " + to_string(scoreMin) + " / 100",
        "Alertes ............. " + to_string(nbAlertes),
        "Pauses prises ....... " + to_string(nbPauses),
        "",
        Console::couleur(Couleur::Gris) + "Trajet enregistré dans la base" + Console::reset()
    }, 40);
}

int SessionTrajet::ecarts15min() const {
    return static_cast<int>(count(ecartsRecents.begin(), ecartsRecents.end(), true));
}
