#pragma once

#include "base.hpp"
#include "menu.hpp"
#include "reaction.hpp"
#include "reglages.hpp"
#include "synchronisation.hpp"

class Boitier {
public:
    void demarrer();

private:
    Base base;
    Reglages reglages;
    Menu menu;
    TestReactionClavier testReaction;
    Synchronisation synchro;

    void afficherTitre() const;
    bool autotest();
    void boucle();
    void demarrerTrajet();
    void lancerTestReaction();
    void afficherHistorique();
    void afficherAlertes();
    void synchroniser();
    void eteindre();
};
