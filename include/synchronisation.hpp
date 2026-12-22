#pragma once

#include <string>

struct ResultatSynchro {
    bool reussi = false;
    int trajets = 0;
    int lignes = 0;
    std::string erreur;
};

class Synchronisation {
public:
    ResultatSynchro synchroniser() const;
    bool exporter(std::string& erreur) const;

private:
    std::string executer(const std::string& commande) const;
    static std::string valeur(const std::string& sortie, const std::string& cle);
};
