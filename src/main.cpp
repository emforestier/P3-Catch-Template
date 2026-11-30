#include <iostream>
#include <string>
#include "CampusCompass.h"

int main() {
    CampusCompass compass;
    if (!compass.loadData("data/edges.csv", "data/classes.csv")) {
        compass.loadData("../data/edges.csv", "../data/classes.csv");
    }

    std::string line;
    if (!std::getline(std::cin, line) || line.empty()) {
        return 0;
    }

    int numCommands = std::stoi(line);
    for (int i = 0; i < numCommands; ++i) {
        if (!std::getline(std::cin, line)) {
            break;
        }
        std::cout << compass.processCommand(line) << "\n";
    }

    return 0;
}