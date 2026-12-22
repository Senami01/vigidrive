#include "synchronisation.hpp"

#include <array>
#include <cstdio>

using namespace std;

// Les scripts Node.js affichent des lignes CLE=valeur que le boîtier relit
ResultatSynchro Synchronisation::synchroniser() const {
    string sortie = executer("node sync/sync.js");

    ResultatSynchro resultat;
    resultat.erreur = valeur(sortie, "ERREUR");
    string lignes = valeur(sortie, "LIGNES_ENVOYEES");

    if (resultat.erreur.empty() && !lignes.empty()) {
        resultat.reussi = true;
        resultat.lignes = stoi(lignes);
        resultat.trajets = stoi(valeur(sortie, "TRAJETS_ENVOYES"));
    } else if (resultat.erreur.empty()) {
        resultat.erreur = "Node.js introuvable ou dépendances absentes (cd sync && npm install)";
    }
    return resultat;
}

bool Synchronisation::exporter(string& erreur) const {
    string sortie = executer("node sync/export.js");
    erreur = valeur(sortie, "ERREUR");
    return erreur.empty() && !valeur(sortie, "EXPORT_OK").empty();
}

string Synchronisation::executer(const string& commande) const {
    string sortie;
    FILE* flux = popen((commande + " 2>&1").c_str(), "r");
    if (!flux) return sortie;

    array<char, 256> tampon{};
    while (fgets(tampon.data(), tampon.size(), flux)) sortie += tampon.data();
    pclose(flux);
    return sortie;
}

string Synchronisation::valeur(const string& sortie, const string& cle) {
    auto debut = sortie.find(cle + "=");
    if (debut == string::npos) return "";
    debut += cle.size() + 1;
    auto fin = sortie.find('\n', debut);
    return sortie.substr(debut, fin - debut);
}
