#pragma once

#include "base.hpp"
#include "menu.hpp"
#include "reaction.hpp"
#include "reglages.hpp"

#include <string>

class Boitier {
public:
    void demarrer();

private:
    Base base;
    Reglages reglages;
    Menu menu;
    TestReactionClavier testReaction;

    void afficherTitre() const;
    bool autotest();
    void boucle();
    void demarrerTrajet();
    void lancerTestReaction();
    void afficherHistorique();
    void afficherAlertes();
    void bientot(const std::string& fonction) const;
    void eteindre();
};
