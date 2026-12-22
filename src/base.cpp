#include "base.hpp"

#include <fstream>
#include <sstream>

using namespace std;

namespace {

// Requête préparée, libérée toute seule à la fin du bloc
class Requete {
public:
    Requete(sqlite3* db, const char* sql) {
        if (db) sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr);
    }
    ~Requete() { sqlite3_finalize(stmt); }

    void lier(int i, int valeur) { sqlite3_bind_int(stmt, i, valeur); }
    void lier(int i, double valeur) { sqlite3_bind_double(stmt, i, valeur); }
    void lier(int i, const string& valeur) { sqlite3_bind_text(stmt, i, valeur.c_str(), -1, SQLITE_TRANSIENT); }
    void lierVide(int i) { sqlite3_bind_null(stmt, i); }

    bool executer() { return stmt && sqlite3_step(stmt) == SQLITE_DONE; }
    bool ligneSuivante() { return stmt && sqlite3_step(stmt) == SQLITE_ROW; }

    int entier(int colonne) { return sqlite3_column_int(stmt, colonne); }
    double reel(int colonne) { return sqlite3_column_double(stmt, colonne); }
    string texte(int colonne) {
        auto valeur = sqlite3_column_text(stmt, colonne);
        return valeur ? reinterpret_cast<const char*>(valeur) : "";
    }

private:
    sqlite3_stmt* stmt = nullptr;
};

}

Base::~Base() {
    fermer();
}

bool Base::ouvrir(const string& chemin) {
    if (sqlite3_open(chemin.c_str(), &db) != SQLITE_OK) {
        fermer();
        return false;
    }
    sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);
    return true;
}

void Base::fermer() {
    if (db) {
        sqlite3_close(db);
        db = nullptr;
    }
}

bool Base::creerTables(const string& fichierSchema) {
    ifstream fichier(fichierSchema);
    if (!db || !fichier) return false;

    stringstream sql;
    sql << fichier.rdbuf();
    return sqlite3_exec(db, sql.str().c_str(), nullptr, nullptr, nullptr) == SQLITE_OK;
}

int Base::ajouterTrajet(const Trajet& t) {
    Requete r(db, "INSERT INTO trajets (conducteur, date_debut) VALUES (?, ?)");
    r.lier(1, t.conducteur);
    r.lier(2, t.dateDebut);
    if (!r.executer()) return 0;
    return static_cast<int>(sqlite3_last_insert_rowid(db));
}

void Base::terminerTrajet(const Trajet& t) {
    Requete r(db, "UPDATE trajets SET date_fin = ?, distance_km = ? WHERE id = ?");
    r.lier(1, t.dateFin);
    r.lier(2, t.distanceKm);
    r.lier(3, t.id);
    r.executer();
}

void Base::ajouterMesure(const Mesure& m) {
    Requete r(db, "INSERT INTO mesures (trajet_id, horodatage, minutes_conduite, ecarts_voie, score) "
                  "VALUES (?, ?, ?, ?, ?)");
    r.lier(1, m.trajetId);
    r.lier(2, m.horodatage);
    r.lier(3, m.minutesConduite);
    r.lier(4, m.ecartsVoie);
    r.lier(5, m.score);
    r.executer();
}

void Base::ajouterTestReaction(const TestReaction& t) {
    Requete r(db, "INSERT INTO tests_reaction (trajet_id, horodatage, temps_ms) VALUES (?, ?, ?)");
    if (t.trajetId) r.lier(1, *t.trajetId);
    else r.lierVide(1);
    r.lier(2, t.horodatage);
    r.lier(3, t.tempsMs);
    r.executer();
}

void Base::ajouterAlerte(const Alerte& a) {
    Requete r(db, "INSERT INTO alertes (trajet_id, horodatage, niveau, message) VALUES (?, ?, ?, ?)");
    r.lier(1, a.trajetId);
    r.lier(2, a.horodatage);
    r.lier(3, a.niveau);
    r.lier(4, a.message);
    r.executer();
}

vector<ResumeTrajet> Base::historique(int limite) {
    Requete r(db,
        "SELECT t.id, t.date_debut, "
        "       CAST(ROUND((julianday(t.date_fin) - julianday(t.date_debut)) * 1440) AS INTEGER), "
        "       t.distance_km, "
        "       COALESCE(CAST(ROUND(AVG(m.score)) AS INTEGER), 0), "
        "       COALESCE(MIN(m.score), 0), "
        "       (SELECT COUNT(*) FROM alertes a WHERE a.trajet_id = t.id AND a.niveau = 'pause_prise') "
        "FROM trajets t "
        "LEFT JOIN mesures m ON m.trajet_id = t.id "
        "WHERE t.date_fin IS NOT NULL "
        "GROUP BY t.id "
        "ORDER BY t.id DESC "
        "LIMIT ?");
    r.lier(1, limite);

    vector<ResumeTrajet> liste;
    while (r.ligneSuivante()) {
        liste.push_back({r.entier(0), r.texte(1), r.entier(2), r.reel(3), r.entier(4), r.entier(5), r.entier(6)});
    }
    return liste;
}

vector<Alerte> Base::alertes(int limite) {
    Requete r(db, "SELECT id, trajet_id, horodatage, niveau, message FROM alertes ORDER BY id DESC LIMIT ?");
    r.lier(1, limite);

    vector<Alerte> liste;
    while (r.ligneSuivante()) {
        liste.push_back({r.entier(0), r.entier(1), r.texte(2), r.texte(3), r.texte(4)});
    }
    return liste;
}

// Format ISO 8601 en heure locale : 2026-12-22 14:05:00
string Base::horodatage(time_t t) {
    tm date{};
    localtime_r(&t, &date);
    char texte[20];
    strftime(texte, sizeof texte, "%Y-%m-%d %H:%M:%S", &date);
    return texte;
}
