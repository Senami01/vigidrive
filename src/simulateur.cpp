#include "simulateur.hpp"

#include <algorithm>
#include <cmath>

using namespace std;

namespace {

const double SEUIL_DECALAGE_CM = 50.0;
const double SEUIL_VOLANT_DEG = 15.0;

}

Simulateur::Simulateur() : generateur(random_device{}()) {}

// Plus on roule sans pause, plus la trajectoire et le volant deviennent irréguliers
LectureCapteurs Simulateur::lireCapteurs(int minutesSansPause) {
    double fatigue = minutesSansPause / 60.0;

    normal_distribution<double> vitesse(95.0, 8.0);
    normal_distribution<double> decalage(0.0, 15.0 + 12.0 * fatigue);
    normal_distribution<double> volant(0.0, 4.0 + 3.0 * fatigue);

    LectureCapteurs lecture;
    lecture.vitesseKmh = clamp(vitesse(generateur), 60.0, 130.0);
    lecture.decalageCm = decalage(generateur);
    lecture.correctionVolantDeg = volant(generateur);
    return lecture;
}

bool Simulateur::estUnEcart(const LectureCapteurs& lecture) {
    return abs(lecture.decalageCm) > SEUIL_DECALAGE_CM
        || abs(lecture.correctionVolantDeg) > SEUIL_VOLANT_DEG;
}
