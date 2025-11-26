#include "Scheduler.hpp"
#include <iostream>
#include <vector>
#include <thread>
#include <chrono>
#include <random>

void runSimulation(int numPrinters, int durationSec) {
    Config config;
    Scheduler scheduler(config, numPrinters);
    
    std::cout << "\n🎮 SIMULATION: " << durationSec << "s avec " 
              << numPrinters << " imprimante(s)\n" << std::endl;
    
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<> dist(0.0, 1.0);
    std::uniform_int_distribution<> sleepDist(0, 5000);
    
    auto startTime = std::chrono::steady_clock::now();
    std::vector<std::thread> jobThreads;
    
    // Créer des threads qui soumettent des jobs
    for (int t = 0; t < 5; t++) {
        jobThreads.emplace_back([&, t]() {
            while (true) {
                auto now = std::chrono::steady_clock::now();
                auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                    now - startTime).count();
                
                if (elapsed >= durationSec) break;
                
                // Soumettre job avec probabilité
                if (dist(gen) < 0.3) {
                    scheduler.submitJob(scheduler.generateRandomJob());
                }
                
                // Attente aléatoire entre jobs
                std::this_thread::sleep_for(
                    std::chrono::milliseconds(sleepDist(gen)));
            }
        });
    }
    
    // Thread d'affichage de statut
    std::thread statusThread([&]() {
        while (true) {
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                now - startTime).count();
            
            if (elapsed >= durationSec) break;
            
            std::this_thread::sleep_for(std::chrono::seconds(5));
            scheduler.printStatus();
        }
    });
    
    // Attendre la fin
    for (auto& t : jobThreads) {
        if (t.joinable()) t.join();
    }
    
    std::cout << "\n⏳ Attente de la fin des travaux en cours...\n" << std::endl;
    scheduler.waitIdle();
    
    if (statusThread.joinable()) statusThread.join();
    
    std::cout << "\n🎉 SIMULATION TERMINÉE\n" << std::endl;
    scheduler.printStatus();
}

void testConcurrentArrival(int numPrinters, int numJobs) {
    Config config;
    Scheduler scheduler(config, numPrinters);
    
    std::cout << "\n🧪 TEST: Arrivées simultanées avec " 
              << numPrinters << " imprimante(s)\n" << std::endl;
    
    // Créer batch de jobs
    std::vector<Job> batch;
    for (int i = 0; i < numJobs; i++) {
        batch.push_back(scheduler.generateRandomJob());
    }
    
    // Soumettre simultanément depuis plusieurs threads
    std::vector<std::thread> threads;
    for (size_t i = 0; i < batch.size(); i++) {
        threads.emplace_back([&, i]() {
            scheduler.submitJob(batch[i]);
        });
    }
    
    for (auto& t : threads) {
        if(t.joinable()) t.join();
    }
    
    while (scheduler.getStats().inQueue > 0)
    {
        std::this_thread::sleep_for(std::chrono::seconds(5));
        scheduler.printStatus();
    }
    
    scheduler.waitIdle();
    
    std::cout << "\n✅ Test terminé\n" << std::endl;
    scheduler.printStatus();
}

int main() {
    std::cout << "--------------------------------------------\n"
              << "      SYSTÈME D'IMPRESSION INTELLIGENT      \n"
              << "--------------------------------------------\n" << std::endl;
    
    int choice;
    
    while (true) {
        std::cout << "\nMENU \n"
                  << "--------------------------------------------\n"
                  << "1. Simulation (3 imprimantes, 30s)\n"
                  << "2. Simulation (5 imprimantes, 45s)\n"
                  << "3. Parametres personnalises\n"
                  << "4. Test arrivees concurrentes\n"
                  << "5. Quitter\n"
                  << "--------------------------------------------\n"
                  << "Choix: ";
        
        std::cin >> choice;
        
        if (std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cout << "  Choix invalide!\n";
            continue;
        }
        
        switch (choice) {
            case 1:
                runSimulation(3, 30);
                break;
            case 2:
                runSimulation(5, 45);
                break;
            case 3: {
                int numPrinters, durationSec;
                while (1) {
                std::cout << "Nombre d'imprimantes: ";
                std::cin >> numPrinters;
                std::cout << "Nombre d'utlisateurs: ";
                std::cin >> durationSec;
                if (numPrinters > 0 && numPrinters <= MAX_PRINTERS && durationSec > 0 && durationSec < MAX_DURATION) {
                    break;
                }
                std::cout << "\n    Valeur invalide!\n";
                };
                runSimulation(numPrinters, durationSec);
                break;
            }
            case 4: {
                int numPrinters, numJobs;
                while (1) {
                std::cout << "Nombre d'imprimantes: ";
                std::cin >> numPrinters;
                std::cout << "Nombre d'utlisateurs: ";
                std::cin >> numJobs;
                if (numPrinters > 0 && numPrinters <= MAX_PRINTERS && numJobs > 0 && numJobs < MAX_USERS) {
                    break;
                }
                std::cout << "  Valeur invalide!\n";
                };
                testConcurrentArrival(numPrinters,numJobs);
                break;
            }
            case 5:
                std::cout << "\nMerci d'etre passe, Au revoir!\n" << std::endl;
                return 0;
            default:
                std::cout << "  Choix invalide!\n";
        }
    }
    
    return 0;
}