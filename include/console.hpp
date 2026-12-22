#pragma once

#include <string>
#include <vector>

enum class Couleur { Normal, Gris, Blanc, Cyan, Bleu, Vert, Jaune, Rouge };

class Console {
public:
    static std::string couleur(Couleur c);
    static std::string gras();
    static std::string reset();

    static void effacer();
    static void attendre(int ms);

    static int largeur(const std::string& texte);
    static std::string repeter(const std::string& motif, int fois);
    static std::string completer(const std::string& texte, int taille, const std::string& motif = " ");
    static void cadre(const std::string& titre, const std::vector<std::string>& lignes, int taille);
    static std::string barre(int valeur, int max, int taille);
    static std::string secondes(int ms);

    static std::string lireLigne(const std::string& invite);
    static int lireEntier(const std::string& invite, int min, int max);
};
