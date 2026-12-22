-- Requêtes d'analyse sur la base centrale (utilisées par sync/export.js)

-- Score moyen et minimal par trajet
SELECT trajet_id, ROUND(AVG(score)) AS score_moyen, MIN(score) AS score_min
FROM mesures
GROUP BY trajet_id
ORDER BY trajet_id;

-- Temps de réaction moyen selon l'heure de la journée
SELECT EXTRACT(HOUR FROM horodatage) AS heure, ROUND(AVG(temps_ms)) AS reaction_ms
FROM tests_reaction
GROUP BY heure
ORDER BY heure;

-- Nombre de pauses conseillées par conducteur
SELECT t.conducteur, COUNT(*) AS pauses_conseillees
FROM alertes a
JOIN trajets t ON t.id = a.trajet_id
WHERE a.niveau = 'pause'
GROUP BY t.conducteur;

-- Courbe du score du dernier trajet
SELECT m.minutes_conduite AS minute, m.score
FROM mesures m
WHERE m.trajet_id = (SELECT MAX(id) FROM trajets)
ORDER BY m.minutes_conduite;

-- Dernières alertes du dernier trajet
SELECT to_char(a.horodatage, 'HH24:MI') AS heure, a.niveau, a.message
FROM alertes a
WHERE a.trajet_id = (SELECT MAX(id) FROM trajets)
ORDER BY a.horodatage DESC, a.id DESC
LIMIT 6;
