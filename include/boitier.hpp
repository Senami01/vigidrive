#pragma once

#include "menu.hpp"
#include "reaction.hpp"
#include "reglages.hpp"

#include <string>

class Boitier {
public:
    void demarrer();

private:
    Reglages reglages;
    Menu menu;
    TestReactionClavier testReaction;

    void afficherTitre() const;
    bool autotest();
    void boucle();
    void lancerTestReaction();
    void bientot(const std::string& fonction) const;
    void eteindre() const;
};
