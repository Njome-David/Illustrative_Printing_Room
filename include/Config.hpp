#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <string>
#include <vector>

#define MAX_PRINTERS 10
#define MAX_USERS 100
#define MAX_DURATION 100

struct Config {
    // Paramètres d'impression
    int minPrintTime = 3;
    int maxPrintTime = 10;
    int maxWaitingTime = 20;
    
    // Coefficients de score (doivent sommer à 1.0)
    double alpha = 0.35;    // Priorite
    double beta = 0.25;     // Temps d'execution
    double gamma = 0.30;    // Temps d'attente
    double delta = 0.10;    // Compatibilité couleur
    
    // Noms d'utilisateurs pour génération aleatoire de jobs
    std::vector<std::string> userNames = {
        "Alain", "Lauraine", "Marie", "David", "Thomas", "Nana", "Robert", 
        "Anne", "Ivan", "Juslin", "Martine", "Elie", "Zambo", "Serena", "Herve"
    };
    
    std::vector<std::string> printerNames = {
        "Eric", "Julien", "Christian", "Daniel", "Ryan", 
        "Benoit", "Landry", "Raoul", "Hubert", "Dylan"
    };

    //Les 5 niveaux de priorite (Ordre croissant) allant de 1-5
    std::vector<std::string> priorityNames = {
        "Etudiant", "Charge de TD", "Professeur", "Administration", "Examen", 
    };
    
    bool validate() const {   // Utile ?
        if (minPrintTime <= 0 || maxPrintTime <= minPrintTime) return false;
        if (maxWaitingTime <= 0) return false;
        
        double sum = alpha + beta + gamma + delta;
        return sum == 1.0;
    }
};

#endif