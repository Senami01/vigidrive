#pragma once

#include <random>

struct LectureCapteurs {
    double vitesseKmh = 0;
    double decalageCm = 0;
    double correctionVolantDeg = 0;
};

class Simulateur {
public:
    Simulateur();

    LectureCapteurs lireCapteurs(int minutesSansPause);
    static bool estUnEcart(const LectureCapteurs& lecture);

private:
    std::mt19937 generateur;
};
