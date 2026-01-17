#ifndef SCHEDULER_HPP
#define SCHEDULER_HPP

#include "Job.hpp"
#include "Printer.hpp"
#include "Score.hpp"
#include "Config.hpp"
#include <queue>
#include <vector>
#include <memory>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <random>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cmath>

struct Statistics {
    std::atomic<int> totalSubmitted{0};   // Que fait cette ligne ??
    std::atomic<int> totalCompleted{0};
    std::atomic<int> inQueue{0};
    
    std::vector<Job> completedJobs;
    mutable std::mutex statsMutex;
    
    void addCompleted(const Job& job) {
        std::lock_guard<std::mutex> lock(statsMutex);  // Pourquoi le mutex?
        completedJobs.push_back(job);
    }
    
    double getAvgWaitTime() const {
        std::lock_guard<std::mutex> lock(statsMutex);
        if (completedJobs.empty()) return 0.0;
        
        double sum = 0;
        for (const auto& j : completedJobs) {
            // sum += std::chrono::duration<double>(j.startTime - j.arrivalTime).count();
            sum += j.getWaitTime();
        }
        return sum / completedJobs.size();
    }
/*
    double getStdDevWaitTime() const {
        std::lock_guard<std::mutex> lock(statsMutex);
        if (completedJobs.empty()) return 0.0;

        double sum = 0;
        for (const auto& j : completedJobs) {
            // sum += std::chrono::duration<double>(j.startTime - j.arrivalTime).count();
            sum += (j.getWaitTime())*(j.getWaitTime());
        }

        double variance = (sum / completedJobs.size()) - (getAvgWaitTime()*getAvgWaitTime());
        return std::sqrt(variance);
    }*/
    
    double getAvgTurnaroundTime() const {
        std::lock_guard<std::mutex> lock(statsMutex);
        if (completedJobs.empty()) return 0.0;
        
        double sum = 0;
        for (const auto& j : completedJobs) {
            sum += j.getTurnaroundTime();
        }
        return sum / completedJobs.size();
    }
};

class Scheduler {
private:
    Config config;
    ScoreCalculator scoreCalc;
    
    std::vector<std::unique_ptr<Printer>> printers;
    std::priority_queue<Job> jobQueue;
    Statistics stats;

    // Nouvelle variable pour la fenêtre de groupement
    std::chrono::milliseconds batchWindow{20};  // 20ms de fenêtre
    
    std::mutex queueMutex;
    std::condition_variable queueCV;
    std::atomic<bool> running{true};
    
    std::thread schedulerThread;
    std::mutex outputMutex;  // Pour synchroniser les sorties console

public:
    explicit Scheduler(const Config& cfg, int numPrinters) 
        : config(cfg), scoreCalc(cfg)
    {
        // Créer les imprimantes
        for (int i = 0; i < numPrinters; i++) {
            std::string name = config.printerNames[i];
            
            printers.push_back(std::make_unique<Printer>(
                i, name,
                [this](int printerId, const Job& job) { 
                    this->onJobComplete(printerId, job); 
                }
            ));
        }
        
        schedulerThread = std::thread(&Scheduler::scheduleLoop, this);
        
        printSafe("Système initialisé avec " + std::to_string(numPrinters) + " imprimante(s)");
    }
    
    ~Scheduler() {
        running = false;
        queueCV.notify_all();
        if (schedulerThread.joinable()) {
            schedulerThread.join();
        }
    }
    
    // Soumettre un job (thread-safe)
    void submitJob(const Job& job) {
        std::lock_guard<std::mutex> lock(queueMutex);
        
        Job newJob = job;
        stats.totalSubmitted++;
        stats.inQueue++;
        
        // Calculer score pour chaque imprimante et prendre le meilleur

        // Cette partie du code dans cette version du projet pourait etre vue comme inutile, mais elle est la pour une amelioration subsequente du projet ou on pouraait avoir different types d'imprimantes et donc des score differents pour chaque imprimante
        double bestScore = -1.0;
        for (const auto& printer : printers) {
            scoreCalc.updateScore(newJob, *printer);
            if (newJob.currentScore > bestScore) {
                bestScore = newJob.currentScore;
            }
        }
        
        jobQueue.push(newJob);
        
        std::ostringstream oss;
            oss << ">>  Job #" << newJob.id << " (" << newJob.userName << ") "
            << newJob.getTypeStr() << " - " << newJob.durationSec << "s "
            << "[" << newJob.priorityName << "] | Score: " 
            << std::fixed << std::setprecision(3) << newJob.currentScore;
        printSafe(oss.str());
        
        queueCV.notify_one();
    }
    
    // Générer job aléatoire
    Job generateRandomJob() {
        static std::random_device rd;
        static std::mt19937 gen(rd());
        
        std::uniform_int_distribution<> durDist(config.minPrintTime, config.maxPrintTime);
        std::uniform_int_distribution<> prioDist(0, 4);
        std::uniform_int_distribution<> nameDist(0, config.userNames.size() - 1);
        std::uniform_real_distribution<> colorDist(0.0, 1.0);
        
        // 40% de chances d'avoir un job en couleur
        PrintType type = colorDist(gen) < 0.4 ? PrintType::COLOR : PrintType::BW;
        
        return Job(config.userNames[nameDist(gen)], 
                   durDist(gen), prioDist(gen) + 1,config.priorityNames[prioDist(gen)], type);
    }
    
    // Attendre que tout soit terminé
    void waitIdle() {
        while (stats.inQueue > 0 || anyPrinterBusy()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }
    
    // Afficher le statut
    void printStatus() {
        std::ostringstream oss;
        oss << "\n|--------------------------------------------|\n"
            << "|       STATUT DU SYSTÈME D'IMPRESSION       |\n"
            << "|--------------------------------------------|\n"
            << "| Jobs soumis    : " << std::setw(6) << stats.totalSubmitted.load() << "                    |\n"
            << "| En attente     : " << std::setw(6) << stats.inQueue.load() << "                    |\n"
            << "| Terminés       : " << std::setw(6) << stats.totalCompleted.load() << "                    |\n"
            << "| Attente moy.   : " << std::setw(6) << std::fixed << std::setprecision(2) 
            << stats.getAvgWaitTime() << "s                   |\n"
            << "| Turnaround moy.: " << std::setw(6) << stats.getAvgTurnaroundTime() << "s                   |\n"
            << "|--------------------------------------------|\n";
        
        for (const auto& printer : printers) {
            oss << "| " << std::setw(42) << std::left;
            
            if (printer->isBusy()) {
                auto job = printer->getCurrentJob();
                if (job) {
                    oss << (printer->getFormattedName() + ": Job #" + 
                           std::to_string(job->id) + " " + job->userName);
                }
            } else {
                oss << (printer->getFormattedName() + ": LIBRE");
            }
            oss << " |\n";
        }
        
        oss << "|--------------------------------------------|\n";
        
        printSafe(oss.str());
    }
    
    const Statistics& getStats() const { return stats; }

private:
    void scheduleLoop() {
        while (running) {
            std::unique_lock<std::mutex> lock(queueMutex);
            
            queueCV.wait(lock, [this]() { 
                return !running || (!jobQueue.empty() && hasAvailablePrinter()); 
            });
            
            if (!running) break;

            // Attendre la fenêtre de groupement pour arrivées simultanées, car il avait ete constate que lors des precedents essais l'ordonnanceur donnait des imprimantes a certains Jobs mois prioritaires que d'autres lorsqu'ils son arrives en meme temps
            lock.unlock();  // Libérer pendant l'attente
            std::this_thread::sleep_for(batchWindow);  // 20ms d'attente
            lock.lock();
        
            // Maintenant tous les jobs "simultanés" sont arrivés
            
            // Recalculer les scores (vieillissement)
            updateAllScores();
            
            // Assigner aux imprimantes disponibles
            assignJobs();
        }
    }
    
    // Recalcule les scores et reclasse les jobs en attente
    void updateAllScores() {
        if (jobQueue.empty()) return;
        
        std::vector<Job> temp;
        while (!jobQueue.empty()) {
            temp.push_back(jobQueue.top());
            jobQueue.pop();
        }
        
        for (auto& job : temp) {
            double bestScore = -1.0;
            for (const auto& printer : printers) {
                scoreCalc.updateScore(job, *printer);
                if (job.currentScore > bestScore) {
                    bestScore = job.currentScore;
                }
            }
            jobQueue.push(job);
        }
    }
    
    void assignJobs() {
        std::vector<Job> unassigned;
        
        while (!jobQueue.empty()) {
            Job job = jobQueue.top();
            jobQueue.pop();
            
            bool assigned = false;
            for (auto& printer : printers) {
                if (!printer->isBusy()) {
                    if (printer->assignJob(job)) {
                        assigned = true;
                        stats.inQueue--;
                        
                        std::ostringstream oss;
                        oss << "$$  " << printer->getFormattedName() 
                            << " démarre Job #" << job.id << " (" << job.userName 
                            << ") en " << job.getTypeStr();
                        printSafe(oss.str());
                        break;
                    }
                }
            }
            
            if (!assigned) {
                unassigned.push_back(job);
            }
        }
        
        for (const auto& job : unassigned) {
            jobQueue.push(job);
        }
    }
    
    void onJobComplete(int printerId, const Job& job) {
        stats.totalCompleted++;
        stats.addCompleted(job);
        
        std::ostringstream oss;
        oss << "** " << printers[printerId]->getFormattedName() 
            << " a terminé Job #" << job.id << " (" << job.userName << ") "
            << "- Attente: " << std::fixed << std::setprecision(2)
            << std::chrono::duration<double>(job.startTime - job.arrivalTime).count() << "s";
        printSafe(oss.str());
        
        queueCV.notify_one();
    }
    
    bool hasAvailablePrinter() const {
        for (const auto& printer : printers) {
            if (!printer->isBusy()) return true;
        }
        return false;
    }
    
    bool anyPrinterBusy() const {
        for (const auto& printer : printers) {
            if (printer->isBusy()) return true;
        }
        return false;
    }
    
    void printSafe(const std::string& msg) {
        std::lock_guard<std::mutex> lock(outputMutex);
        std::cout << msg << std::endl;
    }
};

#endif