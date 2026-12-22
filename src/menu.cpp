#include "menu.hpp"
#include "console.hpp"

void Menu::afficher() const {
    Console::effacer();
    Console::bloc("MENU PRINCIPAL", {
        "1. Démarrer un trajet",
        "2. Test de réaction",
        "3. Historique des trajets",
        "4. Alertes et pauses",
        "5. Réglages",
        "6. Synchroniser",
        "0. Éteindre"
    });
}

int Menu::lireChoix() const {
    return Console::lireEntier("\nVotre choix : ", 0, 6);
}
