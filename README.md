# Système d'Impression Intelligent 

## 🎯 Caractéristiques

### Architecture optimisée
- **Thread-safe** : Tous les accès concurrents sont synchronisés avec `std::mutex` et `std::condition_variable`
- **Priority queue** : Utilise `std::priority_queue` pour O(log n) insertion/extraction
- **Threads optimisés** : Un thread par imprimante + un thread scheduler central
- **Aucune superposition d'affichage** : Mutex dédié pour les sorties console

### Système de score multi-critères
```
Score = α·Priorité + β·DuréeCourte + γ·Attente + δ·Compatibilité
```

- **α (0.35)** : Priorité utilisateur (1-5)
- **β (0.25)** : Favorise jobs courts
- **γ (0.30)** : Vieillissement (FCFS après attente)
- **δ (0.10)** : Compatibilité couleur (N&B préféré)

### Gestion des égalités
En cas de scores identiques, **FIFO strict** par ID de job.

### Couleur et compatibilité
- Toutes les imprimantes sont **homogènes** (couleur + N&B)
- **Préfèrent le N&B** : légère pénalité pour jobs couleur
- Compatibilité : 1.0 pour N&B, 0.8 pour couleur

## 📁 Structure

```
.
├── Config.hpp          # Configuration système
├── Job.hpp            # Définition des travaux
├── Printer.hpp        # Imprimante thread-safe
├── Score.hpp          # Calcul de score
├── Scheduler.hpp      # Ordonnanceur principal
├── main.cpp           # Programme principal
├── Makefile           # Compilation
└── tests/
    └── test_system.cpp # Tests unitaires
```

## 🔧 Compilation

```bash
# Compiler le programme principal
make

# Compiler et exécuter les tests
make test

# Exécuter
make run

# Nettoyer
make clean
```

## 🧪 Tests

Les tests couvrent :
1. ✅ Création de jobs
2. ✅ Calcul de score
3. ✅ Priority queue avec égalités (FIFO)
4. ✅ Vieillissement (aging)
5. ✅ Soumissions concurrentes (50 jobs, 10 threads)
6. ✅ Score de compatibilité couleur
7. ✅ Statistiques système

## 📊 Statistiques collectées

Pour **interface Qt** future :
- Jobs soumis / en attente / terminés
- Temps d'attente moyen
- Temps de turnaround moyen
- État de chaque imprimante en temps réel
- Job en cours sur chaque imprimante
- Historique des jobs terminés avec timestamps

## 🎮 Utilisation

Le programme offre 3 modes :
1. **Simulation 3 imprimantes (30s)** : Test standard
2. **Simulation 5 imprimantes (45s)** : Charge élevée
3. **Test arrivées concurrentes** : 15 jobs simultanés

### Affichage formaté
```
╔════════════════════════════════════════════╗
║       STATUT DU SYSTÈME D'IMPRESSION       ║
╠════════════════════════════════════════════╣
║ Jobs soumis    :     50                    ║
║ En attente     :      3                    ║
║ Terminés       :     47                    ║
║ Attente moy.   :   2.34s                   ║
║ Turnaround moy.:   5.67s                   ║
╠════════════════════════════════════════════╣
║ 🟡 Imprimante_1 (Kirk): Job #23 Alice      ║
║ 🟢 Imprimante_2 (Spock): LIBRE             ║
║ 🟡 Imprimante_3 (McCoy): Job #25 Bob       ║
╚════════════════════════════════════════════╝
```

## 🚀 Optimisations

1. **Pas de heap manuel** : `std::priority_queue` plus simple et efficace
2. **Moins de copies** : Passage par référence, `std::move` où possible
3. **Condition variables** : Évite le busy-waiting
4. **Atomic operations** : Pour les compteurs thread-safe
5. **Mutex granulaire** : Un pour la queue, un pour l'affichage

## 📈 Prochaines étapes

- [ ] Interface graphique Qt
- [ ] Visualisation en temps réel de la queue
- [ ] Graphiques de performance
- [ ] Export statistiques CSV
- [ ] Configuration via fichier JSON

## 🔍 Notes techniques

### Résolution des égalités de score
```cpp
bool operator<(const Job& other) const {
    if (std::abs(currentScore - other.currentScore) < 0.0001) {
        return id > other.id; // FIFO en cas d'égalité
    }
    return currentScore < other.currentScore;
}
```

### Thread-safety
- `std::mutex` pour `jobQueue` et sorties console
- `std::atomic<bool>` pour flags d'arrêt
- `std::condition_variable` pour notification inter-threads
- Pas de race conditions possibles

### Complexité
- **Insertion** : O(log n)
- **Extraction** : O(log n)
- **Recalcul scores** : O(n log n) - fait périodiquement
- **Assignment** : O(m) où m = nombre d'imprimantes

