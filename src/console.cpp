#include "console.hpp"

#include <chrono>
#include <cstdio>
#include <iostream>
#include <thread>

using namespace std;

string Console::couleur(Couleur c) {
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

string Console::gras() { return "\033[1m"; }
string Console::reset() { return "\033[0m"; }

void Console::effacer() {
    cout << "\033[2J\033[H" << flush;
}

void Console::attendre(int ms) {
    this_thread::sleep_for(chrono::milliseconds(ms));
}

// Largeur à l'écran : on saute les codes couleur et on compte les caractères UTF-8
int Console::largeur(const string& texte) {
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

string Console::repeter(const string& motif, int fois) {
    string resultat;
    for (int i = 0; i < fois; ++i) resultat += motif;
    return resultat;
}

string Console::completer(const string& texte, int taille, const string& motif) {
    return texte + repeter(motif, taille - largeur(texte));
}

void Console::cadre(const string& titre, const vector<string>& lignes, int taille) {
    const string bord = couleur(Couleur::Cyan);
    int reste = taille - largeur(titre) - 2;
    int gauche = reste / 2;

    cout << bord << "┌" << repeter("─", gauche) << " " << reset()
         << gras() << titre << reset()
         << bord << " " << repeter("─", reste - gauche) << "┐" << reset() << "\n";

    for (const auto& ligne : lignes) {
        cout << bord << "│" << reset() << " " << completer(ligne, taille - 2) << " "
             << bord << "│" << reset() << "\n";
    }

    cout << bord << "└" << repeter("─", taille) << "┘" << reset() << "\n";
}

string Console::barre(int valeur, int max, int taille) {
    int plein = max > 0 ? valeur * taille / max : 0;
    return repeter("█", plein) + repeter("░", taille - plein);
}

// 380 ms -> "0,38 s"
string Console::secondes(int ms) {
    char texte[16];
    snprintf(texte, sizeof texte, "%d,%02d s", ms / 1000, (ms % 1000) / 10);
    return texte;
}

string Console::lireLigne(const string& invite) {
    cout << invite << flush;
    string ligne;
    if (!getline(cin, ligne)) return "0";
    return ligne;
}

int Console::lireEntier(const string& invite, int min, int max) {
    while (true) {
        string saisie = lireLigne(invite);
        if (cin.eof()) return min;

        try {
            size_t lu = 0;
            int valeur = stoi(saisie, &lu);
            if (lu == saisie.size() && valeur >= min && valeur <= max) return valeur;
        } catch (...) {
        }

        cout << couleur(Couleur::Rouge) << "  Entrez un nombre entre " << min << " et " << max
             << reset() << "\n";
    }
}
