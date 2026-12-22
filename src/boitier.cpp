#include "boitier.hpp"
#include "console.hpp"

#include <chrono>
#include <filesystem>
#include <iostream>

namespace {

const std::string DOSSIER_DONNEES = "data";
const std::string FICHIER_REGLAGES = "data/reglages.conf";

void ligneAutotest(const std::string& element, bool ok) {
    std::cout << "  " << Console::completer(element + " ", 26, ".") << " ";
    if (ok)
        std::cout << Console::couleur(Couleur::Vert) << "✔ OK" << Console::reset() << "\n";
    else
        std::cout << Console::couleur(Couleur::Rouge) << "✘ ERREUR" << Console::reset() << "\n";
    Console::attendre(350);
}

void attendreEntree() {
    Console::lireLigne(Console::couleur(Couleur::Gris) + "\nAppuyez sur ENTRÉE pour revenir au menu." + Console::reset());
}

}

void Boitier::demarrer() {
    reglages.charger(FICHIER_REGLAGES);

    Console::effacer();
    afficherTitre();

    if (!autotest()) {
        std::cout << Console::couleur(Couleur::Rouge) << "\nAutotest échoué, le boîtier ne peut pas démarrer."
                  << Console::reset() << "\n";
        return;
    }

    std::cout << "\nConducteur : " << Console::gras() << reglages.conducteur << Console::reset() << "\n"
              << Console::couleur(Couleur::Vert) << "Prêt. Bonne route !" << Console::reset() << "\n";
    Console::attendre(1500);

    boucle();
}

void Boitier::afficherTitre() const {
    const std::string bord = Console::couleur(Couleur::Cyan);
    const int taille = 34;

    std::cout << bord << "╔" << Console::repeter("═", taille) << "╗" << Console::reset() << "\n"
              << bord << "║" << Console::reset() << "  " << Console::gras()
              << Console::completer("VIGIDRIVE v1.0", taille - 2) << Console::reset() << bord << "║" << "\n"
              << "║" << Console::reset() << "  " << Console::couleur(Couleur::Gris)
              << Console::completer("Assistant anti-fatigue", taille - 2) << Console::reset() << bord << "║" << "\n"
              << "╚" << Console::repeter("═", taille) << "╝" << Console::reset() << "\n\n";
}

// Les capteurs sont simulés, l'horloge et le dossier de données sont vraiment vérifiés
bool Boitier::autotest() {
    std::cout << Console::couleur(Couleur::Gris) << "Autotest du système…" << Console::reset() << "\n";

    ligneAutotest("Capteur de trajectoire", true);
    ligneAutotest("Capteur du volant", true);

    bool horloge = std::chrono::system_clock::now().time_since_epoch().count() > 0;
    ligneAutotest("Horloge de conduite", horloge);

    std::error_code erreur;
    std::filesystem::create_directories(DOSSIER_DONNEES, erreur);
    bool donnees = std::filesystem::is_directory(DOSSIER_DONNEES);
    ligneAutotest("Dossier de données", donnees);

    // Barre de chargement
    for (int i = 0; i <= 20; ++i) {
        std::cout << "\r  " << Console::couleur(Couleur::Bleu) << "[" << Console::barre(i, 20, 20) << "] "
                  << i * 5 << " %" << Console::reset() << std::flush;
        Console::attendre(40);
    }
    std::cout << "\n";

    return horloge && donnees;
}

void Boitier::boucle() {
    while (true) {
        menu.afficher();

        switch (menu.lireChoix()) {
            case 1: bientot("Démarrer un trajet"); break;
            case 2: lancerTestReaction(); break;
            case 3: bientot("Historique des trajets"); break;
            case 4: bientot("Alertes et pauses"); break;
            case 5:
                reglages.modifier();
                reglages.sauvegarder(FICHIER_REGLAGES);
                break;
            case 6: bientot("Synchronisation"); break;
            case 7: bientot("Export des données"); break;
            case 0:
                eteindre();
                return;
        }
    }
}

void Boitier::lancerTestReaction() {
    int tempsMs = testReaction.lancer();
    if (tempsMs <= 0) return;

    Couleur teinte = tempsMs < 400 ? Couleur::Vert : (tempsMs <= 600 ? Couleur::Jaune : Couleur::Rouge);

    std::cout << "\n  Votre temps : " << Console::gras() << Console::secondes(tempsMs) << Console::reset()
              << "   " << Console::couleur(teinte) << "✔ " << TestReactionClavier::appreciation(tempsMs)
              << Console::reset() << "\n";

    attendreEntree();
}

void Boitier::bientot(const std::string& fonction) const {
    Console::effacer();
    std::cout << Console::gras() << fonction << Console::reset() << "\n"
              << Console::couleur(Couleur::Gris) << "Cette fonction arrive dans la prochaine étape."
              << Console::reset() << "\n";
    attendreEntree();
}

void Boitier::eteindre() const {
    Console::effacer();
    std::cout << Console::couleur(Couleur::Gris) << "Extinction du boîtier…" << Console::reset() << "\n";
    Console::attendre(600);
    std::cout << "À bientôt, " << reglages.conducteur << ".\n";
}
