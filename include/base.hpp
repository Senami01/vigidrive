#pragma once

#include "modeles.hpp"

#include <ctime>
#include <sqlite3.h>
#include <string>
#include <vector>

class Base {
public:
    ~Base();

    bool ouvrir(const std::string& chemin);
    void fermer();
    bool creerTables(const std::string& fichierSchema);

    int ajouterTrajet(const Trajet& t);
    void terminerTrajet(const Trajet& t);
    void ajouterMesure(const Mesure& m);
    void ajouterTestReaction(const TestReaction& r);
    void ajouterAlerte(const Alerte& a);

    std::vector<ResumeTrajet> historique(int limite);
    std::vector<Alerte> alertes(int limite);

    static std::string horodatage(std::time_t t);

private:
    sqlite3* db = nullptr;
};
