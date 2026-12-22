#include "boitier.hpp"
#include "console.hpp"
#include "trajet.hpp"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <iostream>

using namespace std;

namespace {

const string DOSSIER_DONNEES = "data";
const string FICHIER_REGLAGES = "data/reglages.conf";
const string FICHIER_BASE = "data/vigidrive.db";
const string FICHIER_SCHEMA = "sql/schema_sqlite.sql";

void ligneAutotest(const string& element, bool ok) {
    cout << "  " << Console::completer(element + " ", 26, ".") << " ";
    if (ok)
        cout << Console::couleur(Couleur::Vert) << "OK" << Console::reset() << "\n";
    else
        cout << Console::couleur(Couleur::Rouge) << "ERREUR" << Console::reset() << "\n";
    Console::attendre(350);
}

void attendreEntree() {
    Console::lireLigne(Console::couleur(Couleur::Gris) + "\nAppuyez sur ENTRÉE pour revenir au menu." + Console::reset());
}

// "2026-12-22 14:05:00" -> "22/12 14:05"
string dateCourte(const string& horodatage) {
    if (horodatage.size() < 16) return horodatage;
    return horodatage.substr(8, 2) + "/" + horodatage.substr(5, 2) + " " + horodatage.substr(11, 5);
}

}

void Boitier::demarrer() {
    reglages.charger(FICHIER_REGLAGES);

    Console::effacer();
    afficherTitre();

    if (!autotest()) {
        cout << Console::couleur(Couleur::Rouge) << "\nAutotest échoué, le boîtier ne peut pas démarrer.\n"
             << "Lancez le programme depuis la racine du projet." << Console::reset() << "\n";
        return;
    }

    cout << "\nConducteur : " << Console::gras() << reglages.conducteur << Console::reset() << "\n"
         << Console::couleur(Couleur::Vert) << "Prêt. Bonne route !" << Console::reset() << "\n";
    Console::attendre(1500);

    boucle();
}

void Boitier::afficherTitre() const {
    const int taille = 34;

    cout << "╔" << Console::repeter("═", taille) << "╗" << "\n"
         << "║  " << Console::gras() << Console::completer("VIGIDRIVE v1.0", taille - 2) << Console::reset() << "║\n"
         << "║  " << Console::couleur(Couleur::Gris) << Console::completer("Assistant anti-fatigue", taille - 2)
         << Console::reset() << "║\n"
         << "╚" << Console::repeter("═", taille) << "╝" << "\n\n";
}

// Les capteurs sont simulés, le reste est vraiment vérifié
bool Boitier::autotest() {
    cout << Console::couleur(Couleur::Gris) << "Autotest du système…" << Console::reset() << "\n";

    ligneAutotest("Capteur de trajectoire", true);
    ligneAutotest("Capteur du volant", true);

    bool horloge = chrono::system_clock::now().time_since_epoch().count() > 0;
    ligneAutotest("Horloge de conduite", horloge);

    error_code erreur;
    filesystem::create_directories(DOSSIER_DONNEES, erreur);
    bool sqlite = filesystem::is_directory(DOSSIER_DONNEES)
               && base.ouvrir(FICHIER_BASE)
               && base.creerTables(FICHIER_SCHEMA);
    ligneAutotest("Base SQLite", sqlite);

    // Barre de chargement
    for (int i = 0; i <= 20; ++i) {
        cout << "\r  " << Console::couleur(Couleur::Bleu) << "[" << Console::barre(i, 20, 20) << "] "
             << i * 5 << " %" << Console::reset() << flush;
        Console::attendre(40);
    }
    cout << "\n";

    return horloge && sqlite;
}

void Boitier::boucle() {
    while (true) {
        menu.afficher();

        switch (menu.lireChoix()) {
            case 1: demarrerTrajet(); break;
            case 2: lancerTestReaction(); break;
            case 3: afficherHistorique(); break;
            case 4: afficherAlertes(); break;
            case 5:
                reglages.modifier();
                reglages.sauvegarder(FICHIER_REGLAGES);
                break;
            case 6: synchroniser(); break;
            case 0:
                eteindre();
                return;
        }
    }
}

void Boitier::demarrerTrajet() {
    Console::effacer();
    cout << Console::gras() << "NOUVEAU TRAJET" << Console::reset() << "\n"
         << Console::couleur(Couleur::Gris) << "Une minute de conduite dure 0,25 s. Un test de réaction "
         << "vous sera demandé toutes les 30 minutes." << Console::reset() << "\n\n";

    int dureeMinutes = Console::lireEntier("Durée du trajet en minutes (30 à 480, ex. 180) : ", 30, 480);

    SessionTrajet session(base, reglages);
    session.lancer(dureeMinutes);
    attendreEntree();
}

void Boitier::lancerTestReaction() {
    int tempsMs = testReaction.lancer();
    if (tempsMs <= 0) return;

    base.ajouterTestReaction({0, nullopt, Base::horodatage(time(nullptr)), tempsMs});

    Couleur teinte = tempsMs < 400 ? Couleur::Vert : (tempsMs <= 600 ? Couleur::Jaune : Couleur::Rouge);

    cout << "\n  Votre temps : " << Console::gras() << Console::secondes(tempsMs) << Console::reset()
         << "   " << Console::couleur(teinte) << TestReactionClavier::appreciation(tempsMs)
         << Console::reset() << "\n"
         << Console::couleur(Couleur::Gris) << "  Résultat enregistré dans la base" << Console::reset() << "\n";

    attendreEntree();
}

void Boitier::afficherHistorique() {
    Console::effacer();
    cout << Console::gras() << "HISTORIQUE DES TRAJETS" << Console::reset() << "\n\n";

    auto trajets = base.historique(10);
    if (trajets.empty()) {
        cout << Console::couleur(Couleur::Gris) << "  Aucun trajet terminé pour l'instant." << Console::reset() << "\n";
        attendreEntree();
        return;
    }

    cout << Console::couleur(Couleur::Gris)
         << "  N°   Date          Durée   Distance   Score moy.   Score min   Pauses" << Console::reset() << "\n"
         << Console::couleur(Couleur::Gris) << "  " << Console::repeter("─", 68) << Console::reset() << "\n";

    for (const auto& t : trajets) {
        char ligne[128];
        snprintf(ligne, sizeof ligne, "  %-4d %-13s %2d:%02d   %5.0f km   %6d       %6d      %4d",
                      t.id, dateCourte(t.dateDebut).c_str(), t.dureeMinutes / 60, t.dureeMinutes % 60,
                      t.distanceKm, t.scoreMoyen, t.scoreMin, t.nbPauses);
        cout << ligne << "\n";
    }

    attendreEntree();
}

void Boitier::afficherAlertes() {
    Console::effacer();
    cout << Console::gras() << "ALERTES ET PAUSES" << Console::reset()
         << Console::couleur(Couleur::Gris) << "   (15 plus récentes)" << Console::reset() << "\n\n";

    auto alertes = base.alertes(15);
    if (alertes.empty()) {
        cout << Console::couleur(Couleur::Gris) << "  Aucune alerte pour l'instant." << Console::reset() << "\n";
        attendreEntree();
        return;
    }

    for (const auto& a : alertes) {
        Couleur teinte = Couleur::Jaune;
        string etiquette = "Attention";
        if (a.niveau == "pause") { teinte = Couleur::Rouge; etiquette = "Pause"; }
        else if (a.niveau == "pause_prise") { teinte = Couleur::Vert; etiquette = "Pause prise"; }
        else if (a.niveau == "pause_ignoree") { teinte = Couleur::Gris; etiquette = "Pause ignorée"; }

        cout << "  " << Console::couleur(Couleur::Gris) << dateCourte(a.horodatage) << "  trajet n°"
             << Console::completer(to_string(a.trajetId), 4) << Console::reset()
             << Console::couleur(teinte) << Console::completer(etiquette, 15) << Console::reset()
             << a.message << "\n";
    }

    attendreEntree();
}

// Envoie les nouveaux trajets vers PostgreSQL puis met à jour le tableau de bord
void Boitier::synchroniser() {
    Console::effacer();
    cout << Console::gras() << "SYNCHRONISATION" << Console::reset() << "\n\n"
         << "  Envoi vers la base centrale…" << flush;

    ResultatSynchro resultat = synchro.synchroniser();
    if (!resultat.reussi) {
        cout << "\n\n  " << Console::couleur(Couleur::Rouge) << "Échec : " << resultat.erreur
             << Console::reset() << "\n";
        attendreEntree();
        return;
    }

    cout << " " << Console::couleur(Couleur::Vert) << "OK" << Console::reset() << "\n"
         << "  " << resultat.trajets << " trajet(s), " << resultat.lignes << " ligne(s) envoyée(s)\n\n"
         << "  Mise à jour du tableau de bord…" << flush;

    string erreur;
    if (synchro.exporter(erreur))
        cout << " " << Console::couleur(Couleur::Vert) << "OK" << Console::reset() << "\n"
             << Console::couleur(Couleur::Gris) << "  Fichier dashboard/public/data.json à jour" << Console::reset()
             << "\n";
    else
        cout << "\n  " << Console::couleur(Couleur::Rouge) << "Échec : " << erreur << Console::reset() << "\n";

    attendreEntree();
}

void Boitier::eteindre() {
    Console::effacer();
    cout << Console::couleur(Couleur::Gris) << "Extinction du boîtier…" << Console::reset() << "\n";
    base.fermer();
    Console::attendre(600);
    cout << "Base fermée. À bientôt, " << reglages.conducteur << ".\n";
}
