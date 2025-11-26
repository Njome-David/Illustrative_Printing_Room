#ifndef SCORE_HPP
#define SCORE_HPP

#include "Job.hpp"
#include "Printer.hpp"
#include "Config.hpp"
#include <cmath>

class ScoreCalculator {
private:
    Config config;

public:
    explicit ScoreCalculator(const Config& cfg) : config(cfg) {}
    
    void updateScore(Job& job, const Printer& printer) const {
        // Priorite normalisee [0,1] et assigne de son poids dans le score
        double P = config.alpha * (job.priority / 5.0);
        
        // Temps d'execution court favorise [0,1]
        double range = config.maxPrintTime - config.minPrintTime;
        double D = config.beta * (1.0 - (job.durationSec - config.minPrintTime) / range);
        
        // Temps d'attente (vieillissement) [0,1]
        double waitTime = job.getWaitTime();
        double W = config.gamma * std::min(waitTime / config.maxWaitingTime, 1.0);
        
        // Compatibilite couleur [0,1]
        double C = config.delta * printer.getCompatibility(job);
        
        job.currentScore = P + D + W + C;
    }
    
    void setConfig(const Config& cfg) { config = cfg; }  //Utile ??
    const Config& getConfig() const { return config; }
};

#endif