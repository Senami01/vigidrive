#include "menu.hpp"
#include "console.hpp"

void Menu::afficher() const {
    Console::effacer();
    Console::cadre("MENU PRINCIPAL", {
        Console::couleur(Couleur::Jaune) + "▶ " + Console::reset() + Console::gras() + "1. Démarrer un trajet"
            + Console::reset(),
        "  2. Test de réaction",
        "  3. Historique des trajets",
        "  4. Alertes et pauses",
        "  5. Réglages",
        "  6. Synchroniser (PostgreSQL)",
        "  7. Exporter les données",
        Console::couleur(Couleur::Rouge) + "  0. Éteindre" + Console::reset()
    }, 34);
}

int Menu::lireChoix() const {
    return Console::lireEntier("\nVotre choix : ", 0, 7);
}
