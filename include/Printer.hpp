#ifndef PRINTER_HPP
#define PRINTER_HPP

#include "Job.hpp"
#include <mutex>
#include <condition_variable>
#include <thread>
#include <atomic>
#include <optional>
#include <functional>

class Printer {
private:
    int id;
    std::string name;
    bool prefersBW;  //Utile?? Toutes les imprimantes peuvent imprimer en couleur mais préfèrent N&B
    
    std::atomic<bool> busy;
    std::atomic<bool> stopFlag;  //Pourquoi atomic?
    
    mutable std::mutex mtx;
    std::condition_variable cv;
    std::optional<Job> currentJob; //Une imprimante peut ne pas avoir de job courant
    
    std::thread workerThread;
    
    // Callback vers scheduler
    std::function<void(int, const Job&)> onComplete;
    
public:
    Printer(int printerId, const std::string& printerName, 
            std::function<void(int, const Job&)> callback)
        : id(printerId), name(printerName), prefersBW(true),
          busy(false), stopFlag(false), onComplete(callback)
    {
        workerThread = std::thread(&Printer::run, this);
    }
    
    ~Printer() {
        stopFlag = true;
        cv.notify_all();
        if (workerThread.joinable()) {
            workerThread.join();
        }
    }
    
    bool isBusy() const { return busy.load(); }  //Ou est l'interet?
    
    bool assignJob(const Job& job) {
        std::lock_guard<std::mutex> lock(mtx);
        if (busy) return false;
        
        currentJob = job;
        currentJob->assignedPrinter = id;
        currentJob->startTime = std::chrono::steady_clock::now();
        busy = true;
        
        cv.notify_one();    //Reveille l'imprimante??
        return true;
    }
    
    std::string getFormattedName() const {
        return "Imprimante_" + std::to_string(id + 1) + " (" + name + ")";
    }
    
    int getId() const { return id; }
    std::string getName() const { return name; }
    
    std::optional<Job> getCurrentJob() const {
        std::lock_guard<std::mutex> lock(mtx);
        return currentJob;
    }
    
    double getCompatibility(const Job& job) const {
        // Compatibilité parfaite pour N&B, légèrement réduite pour couleur
        return job.isColor() ? 0.8 : 1.0;
    }

private:
    void run() {
        while (!stopFlag) {
            std::unique_lock<std::mutex> lock(mtx);
            
            cv.wait(lock, [this]() {    // Ca fait quoi??
                return stopFlag || (busy && currentJob.has_value()); 
            });
            
            if (stopFlag) break;
            
            if (currentJob.has_value()) {
                Job job = *currentJob;
                lock.unlock();
                
                // Simulation d'impression
                std::this_thread::sleep_for(std::chrono::seconds(job.durationSec));
                
                lock.lock();
                job.endTime = std::chrono::steady_clock::now();
                
                // Notifier scheduler
                if (onComplete) {
                    onComplete(id, job);
                }
                
                currentJob.reset();
                busy = false;
            }
        }
    }
};

#endif