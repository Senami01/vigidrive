#include "reaction.hpp"
#include "console.hpp"

#include <chrono>
#include <iostream>
#include <termios.h>
#include <unistd.h>

TestReactionClavier::TestReactionClavier() : generateur(std::random_device{}()) {}

// Renvoie le temps de réaction en ms, ou 0 si l'entrée est fermée
int TestReactionClavier::lancer() {
    std::uniform_int_distribution<int> attente(2000, 5000);

    while (true) {
        Console::effacer();
        std::cout << Console::gras() << "TEST DE RÉACTION" << Console::reset() << "\n"
                  << Console::couleur(Couleur::Gris) << "Appuyez sur ENTRÉE dès que le signal apparaît."
                  << Console::reset() << "\n\n"
                  << "  Préparez-vous..." << std::flush;

        Console::attendre(attente(generateur));

        // On jette les appuis faits avant le signal
        tcflush(STDIN_FILENO, TCIFLUSH);

        std::cout << "\r\033[2K          " << Console::couleur(Couleur::Vert) << Console::gras()
                  << "██  APPUYEZ MAINTENANT  ██" << Console::reset() << "\n" << std::flush;

        auto debut = std::chrono::steady_clock::now();
        std::string ligne;
        if (!std::getline(std::cin, ligne)) return 0;
        auto fin = std::chrono::steady_clock::now();

        int tempsMs = static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(fin - debut).count());
        if (tempsMs >= 100) return tempsMs;

        std::cout << Console::couleur(Couleur::Jaune) << "\n  Trop tôt ! On recommence." << Console::reset()
                  << std::flush;
        Console::attendre(1500);
    }
}

std::string TestReactionClavier::appreciation(int tempsMs) {
    if (tempsMs < 400) return "Très bon réflexe";
    if (tempsMs <= 600) return "Réflexe correct";
    return "Réflexe lent, la fatigue s'installe peut-être";
}
