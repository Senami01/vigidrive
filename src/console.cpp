#include "console.hpp"

#include <chrono>
#include <cstdio>
#include <iostream>
#include <thread>

std::string Console::couleur(Couleur c) {
    switch (c) {
        case Couleur::Gris:  return "\033[90m";
        case Couleur::Blanc: return "\033[97m";
        case Couleur::Cyan:  return "\033[96m";
        case Couleur::Bleu:  return "\033[94m";
        case Couleur::Vert:  return "\033[92m";
        case Couleur::Jaune: return "\033[93m";
        case Couleur::Rouge: return "\033[91m";
        default:             return "\033[0m";
    }
}

std::string Console::gras() { return "\033[1m"; }
std::string Console::reset() { return "\033[0m"; }

void Console::effacer() {
    std::cout << "\033[2J\033[H" << std::flush;
}

void Console::attendre(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

// Largeur à l'écran : on saute les codes couleur et on compte les caractères UTF-8
int Console::largeur(const std::string& texte) {
    int n = 0;
    for (size_t i = 0; i < texte.size(); ++i) {
        if (texte[i] == '\033') {
            while (i < texte.size() && texte[i] != 'm') ++i;
            continue;
        }
        if ((static_cast<unsigned char>(texte[i]) & 0xC0) != 0x80) ++n;
    }
    return n;
}

std::string Console::repeter(const std::string& motif, int fois) {
    std::string resultat;
    for (int i = 0; i < fois; ++i) resultat += motif;
    return resultat;
}

std::string Console::completer(const std::string& texte, int taille, const std::string& motif) {
    return texte + repeter(motif, taille - largeur(texte));
}

void Console::cadre(const std::string& titre, const std::vector<std::string>& lignes, int taille) {
    const std::string bord = couleur(Couleur::Cyan);
    int reste = taille - largeur(titre) - 2;
    int gauche = reste / 2;

    std::cout << bord << "┌" << repeter("─", gauche) << " " << reset()
              << gras() << titre << reset()
              << bord << " " << repeter("─", reste - gauche) << "┐" << reset() << "\n";

    for (const auto& ligne : lignes) {
        std::cout << bord << "│" << reset() << " " << completer(ligne, taille - 2) << " "
                  << bord << "│" << reset() << "\n";
    }

    std::cout << bord << "└" << repeter("─", taille) << "┘" << reset() << "\n";
}

std::string Console::barre(int valeur, int max, int taille) {
    int plein = max > 0 ? valeur * taille / max : 0;
    return repeter("█", plein) + repeter("░", taille - plein);
}

// 380 ms -> "0,38 s"
std::string Console::secondes(int ms) {
    char texte[16];
    std::snprintf(texte, sizeof texte, "%d,%02d s", ms / 1000, (ms % 1000) / 10);
    return texte;
}

std::string Console::lireLigne(const std::string& invite) {
    std::cout << invite << std::flush;
    std::string ligne;
    if (!std::getline(std::cin, ligne)) return "0";
    return ligne;
}

int Console::lireEntier(const std::string& invite, int min, int max) {
    while (true) {
        std::string saisie = lireLigne(invite);
        if (std::cin.eof()) return min;

        try {
            size_t lu = 0;
            int valeur = std::stoi(saisie, &lu);
            if (lu == saisie.size() && valeur >= min && valeur <= max) return valeur;
        } catch (...) {
        }

        std::cout << couleur(Couleur::Rouge) << "  Entrez un nombre entre " << min << " et " << max
                  << reset() << "\n";
    }
}
