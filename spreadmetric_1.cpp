#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <numeric>
#include <filesystem>

namespace fs = std::filesystem;

struct Solution {
    double time; // Objective 1
    double cost; // Objective 2
};

double calculate_sm1(const std::vector<Solution>& run_set) {
    if (run_set.empty()) return 0.0;

    // Initialize min/max with the first solution's values
    double minTime = run_set[0].time, maxTime = run_set[0].time;
    double minCost = run_set[0].cost, maxCost = run_set[0].cost;

    // Find f_k^max and f_k^min for both objectives
    for (const auto& sol : run_set) {
        if (sol.time < minTime) minTime = sol.time;
        if (sol.time > maxTime) maxTime = sol.time;
        if (sol.cost < minCost) minCost = sol.cost;
        if (sol.cost > maxCost) maxCost = sol.cost;
    }

    // Apply the SM1 formula
    double sum_sq_diff = std::pow(maxTime - minTime, 2) + std::pow(maxCost - minCost, 2);
    return std::sqrt(sum_sq_diff);
}

int main() {
    // Setup Base Variables using your updated structure
    std::string baseFolder = "Greedy"; 
    std::string fileName = "stations50vehicles10(2).txt";
    
    std::string inputPath = baseFolder + "/output/output_" + fileName;
    std::string targetDir = baseFolder + "/spreadmetric1";
    std::string outputPath = targetDir + "/sm1_" + fileName;

    try {
        fs::create_directories(targetDir);
    } catch (const fs::filesystem_error& e) {
        std::cerr << "Directory error: " << e.what() << std::endl;
        return 1;
    }

    std::ifstream inputFile(inputPath);
    std::ofstream outputFile(outputPath, std::ios::app);

    if (!inputFile.is_open()) {
        std::cerr << "Error: Could not open " << inputPath << std::endl;
        return 1;
    }

    std::vector<double> all_sm1s;
    std::vector<Solution> current_run;
    std::string line;
    int exec_count = 0;

    while (std::getline(inputFile, line)) {
        if (line.find("Execution") != std::string::npos && line.find("Pareto") != std::string::npos) {
            if (!current_run.empty()) {
                double sm1 = calculate_sm1(current_run);
                all_sm1s.push_back(sm1);
                outputFile << "Execution " << ++exec_count << " SM1: " << std::fixed << std::setprecision(4) << sm1 << "\n";
                current_run.clear();
            }
        } else if (line.find("Time") != std::string::npos && line.find("Cost") != std::string::npos) {
            Solution sol;
            try {
                size_t t_pos = line.find("Time") + 5;
                size_t c_pos = line.find("Cost") + 5;
                sol.time = std::stod(line.substr(t_pos, line.find('|') - t_pos));
                sol.cost = std::stod(line.substr(c_pos));
                current_run.push_back(sol);
            } catch (...) { continue; }
        }
    }

    // Handle final execution
    if (!current_run.empty()) {
        double sm1 = calculate_sm1(current_run);
        all_sm1s.push_back(sm1);
        outputFile << "Execution " << ++exec_count << " SM1: " << sm1 << "\n";
    }

    // Print the average SM1
    if (!all_sm1s.empty()) {
        double avg_sm1 = std::accumulate(all_sm1s.begin(), all_sm1s.end(), 0.0) / all_sm1s.size();
        outputFile << "---------------------------------------------\n";
        outputFile << "Average Spread Metric 1 (15 Runs): " << avg_sm1 << "\n\n";
    }

    std::cout << "SM1 analysis complete. Results saved in " << targetDir << std::endl;
    return 0;
}