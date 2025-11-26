#include "../include/Job.hpp"
#include "../include/Printer.hpp"
#include "../include/Score.hpp"
#include "../include/Scheduler.hpp"
#include <cassert>
#include <iostream>
#include <cmath>

void testJobCreation() {
    std::cout << "TEST 1: Création de jobs..." << std::flush;
    
    Job::nextId = 0;
    Job j1("Alice", 5, 3, "Professeur", PrintType::BW);
    Job j2("Bob", 8, 5, "Examen", PrintType::COLOR);
    
    assert(j1.id == 1);
    assert(j2.id == 2);
    assert(j1.userName == "Alice");
    assert(j2.isColor() == true);
    assert(j1.isColor() == false);
    
    std::cout << " ✅ PASS\n";
}

void testScoreCalculation() {
    std::cout << "TEST 2: Calcul de score..." << std::flush;
    
    Config config;
    config.alpha = 0.35;
    config.beta = 0.25;
    config.gamma = 0.30;
    config.delta = 0.10;
    
    ScoreCalculator calc(config);
    
    Job j1("Alice", 5, 5, "Examen", PrintType::BW);  // Haute priorité, courte durée, N&B
    Job j2("Bob", 10, 1, "Etudiant", PrintType::COLOR); // Basse priorité, longue durée, Couleur
    
    Printer p(0, "Test", [](int, const Job&){});
    
    calc.updateScore(j1, p);
    calc.updateScore(j2, p);
    
    // j1 devrait avoir un meilleur score
    assert(j1.currentScore > j2.currentScore);
    
    // Score doit être entre 0 et 1
    assert(j1.currentScore >= 0.0 && j1.currentScore <= 1.0);
    assert(j2.currentScore >= 0.0 && j2.currentScore <= 1.0);
    
    std::cout << " ✅ PASS\n";
}

void testPriorityQueue() {
    std::cout << "TEST 3: Priority queue et égalité..." << std::flush;
    
    Job::nextId = 0;
    Job j1("A", 5, 3, "Professeur", PrintType::BW);
    Job j2("B", 5, 3, "Professeur", PrintType::BW);
    Job j3("C", 5, 3, "Professeur", PrintType::BW);
    
    // Même score
    j1.currentScore = 0.75;
    j2.currentScore = 0.75;
    j3.currentScore = 0.75;
    
    std::priority_queue<Job> pq;
    pq.push(j1);
    pq.push(j2);
    pq.push(j3);
    
    // En cas d'égalité, FIFO par ID
    Job first = pq.top(); pq.pop();
    Job second = pq.top(); pq.pop();
    Job third = pq.top(); pq.pop();
    
    assert(first.id == 1);
    assert(second.id == 2);
    assert(third.id == 3);
    
    std::cout << " ✅ PASS\n";
}

void testWaitTimeAging() {
    std::cout << "TEST 4: Vieillissement (attente)..." << std::flush;
    
    Config config;
    config.gamma = 0.5;  // Poids important pour l'attente
    
    ScoreCalculator calc(config);
    
    Job oldJob("Old", 5, 3, "Professeur", PrintType::BW);
    std::this_thread::sleep_for(std::chrono::seconds(2));
    Job newJob("New", 5, 3, "Professeur", PrintType::BW);
    
    Printer p(0, "Test", [](int, const Job&){});
    
    calc.updateScore(oldJob, p);
    calc.updateScore(newJob, p);
    
    // Le job plus ancien devrait avoir un meilleur score
    assert(oldJob.currentScore > newJob.currentScore);
    
    std::cout << " ✅ PASS\n";
}

void testConcurrentSubmission() {
    std::cout << "TEST 5: Soumissions concurrentes..." << std::flush;
    
    Config config;
    Scheduler scheduler(config, 2);
    
    std::vector<std::thread> threads;
    std::atomic<int> submitted{0};
    
    // 3 threads soumettent chacun 5 jobs
    for (int i = 0; i < 3; i++) {
        threads.emplace_back([&]() {
            for (int j = 0; j < 5; j++) {
                scheduler.submitJob(scheduler.generateRandomJob());
                submitted++;
            }
        });
    }
    
    for (auto& t : threads) {
        t.join();
    }
    
    assert(submitted == 15);
    assert(scheduler.getStats().totalSubmitted == 15);
    
    scheduler.waitIdle();
    assert(scheduler.getStats().totalCompleted == 15);
    
    std::cout << " ✅ PASS\n";
}

void testCompatibilityScore() {
    std::cout << "TEST 6: Score de compatibilité couleur..." << std::flush;
    
    Config config;
    config.delta = 0.2;  // Poids pour compatibilité
    
    ScoreCalculator calc(config);
    Printer p(0, "Test", [](int, const Job&){});
    
    Job bwJob("A", 5, 3, "Professeur", PrintType::BW);
    Job colorJob("B", 5, 3, "Professeur", PrintType::COLOR);
    
    calc.updateScore(bwJob, p);
    calc.updateScore(colorJob, p);
    
    // N&B devrait avoir un léger avantage sur la même imprimante
    assert(bwJob.currentScore > colorJob.currentScore);
    
    std::cout << " ✅ PASS\n";
}

void testStatistics() {
    std::cout << "TEST 7: Statistiques..." << std::flush;
    
    Config config;
    config.minPrintTime = 1;
    config.maxPrintTime = 2;
    
    Scheduler scheduler(config, 2);
    
    for (int i = 0; i < 10; i++) {
        scheduler.submitJob(scheduler.generateRandomJob());
    }
    
    scheduler.waitIdle();
    
    const auto& stats = scheduler.getStats();
    
    assert(stats.totalSubmitted == 10);
    assert(stats.totalCompleted == 10);
    assert(stats.inQueue == 0);
    assert(stats.getAvgWaitTime() >= 0.0);
    assert(stats.getAvgTurnaroundTime() > 0.0);
    
    std::cout << " ✅ PASS\n";
}

int main() {
    std::cout << "\n--------------------------------------------\n"
              << "        TESTS SYSTÈME D'IMPRESSION          \n"
              << "--------------------------------------------\n\n";
    
    try {
        testJobCreation();
        testScoreCalculation();
        testPriorityQueue();
        testWaitTimeAging();
        testConcurrentSubmission();
        testCompatibilityScore();
        testStatistics();
        
        std::cout << "\n--------------------------------------------\n"
                  << "           TOUS LES TESTS RÉUSSIS          \n"
                  << "--------------------------------------------\n\n";
        
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n>> ERREUR: " << e.what() << "\n\n";
        return 1;
    }
}