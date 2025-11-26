#ifndef JOB_HPP
#define JOB_HPP

#include <string>
#include <chrono>
#include <atomic>

enum class PrintType { BW, COLOR };

class Job {
public:
    using TimePoint = std::chrono::steady_clock::time_point;
    
    int id;
    std::string userName;
    int durationSec;       // Duree d'execution
    int priority;          // 1-5
    std::string priorityName;
    PrintType type;        // Noir&Blanc ou Couleur
    TimePoint arrivalTime;
    TimePoint startTime;
    TimePoint endTime;
    
    int assignedPrinter;   // Pour retrouver l'ID de l'imprimante vers laquelle le job a ete envoye
    double currentScore;   // Score en temps reel du job
    
    static std::atomic<int> nextId;  //Compteur pour les IDs de chaque job
    
    // Constructeur vide, utile ??
    Job() 
        : id(++nextId), userName(""), durationSec(0), priority(3),priorityName(""),
          type(PrintType::BW), assignedPrinter(-1), currentScore(0.0)
    {
        arrivalTime = std::chrono::steady_clock::now();
        startTime = TimePoint();
        endTime = TimePoint();
    }
    
    Job(const std::string& name, int duration, int prio, const std::string& prioName, PrintType ptype)
        : id(++nextId), userName(name), durationSec(duration), 
          priority(prio),priorityName(prioName), type(ptype), assignedPrinter(-1), currentScore(0.0)
    {
        arrivalTime = std::chrono::steady_clock::now();
        startTime = TimePoint();
        endTime = TimePoint();
    }
    
    double getWaitTime() const {
        auto now = std::chrono::steady_clock::now();
        // Lorsque le job est encore en file d'attente
        if (startTime.time_since_epoch().count() == 0) {
            return std::chrono::duration<double>(now - arrivalTime).count();
        }
        // Lorsque le job a deja recu une imprimante
        return std::chrono::duration<double>(startTime - arrivalTime).count();
    }
    
    double getTurnaroundTime() const {
        if (endTime.time_since_epoch().count() == 0) return 0.0;
        return std::chrono::duration<double>(endTime - arrivalTime).count();
    }
    
    bool isColor() const { return type == PrintType::COLOR; }
    
    std::string getTypeStr() const {
        return type == PrintType::COLOR ? "Couleur" : "Noir&Blanc";
    }
    
    // Pour priority_queue (max-tas basé sur score), on defini l'operateur pour organiser le tas
    bool operator<(const Job& other) const {
        if (currentScore == other.currentScore) {
            return id > other.id; // En cas d'égalité de score, le job genere en premier est choisi
        }
        return currentScore < other.currentScore;
    }
};

std::atomic<int> Job::nextId(0); //Compteur initialise

#endif