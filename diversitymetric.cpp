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
    double f1; // Time
    double f2; // Cost
};

// --- Diversity Metric (Delta) Calculation ---
double calculate_delta(std::vector<Solution> Pareto, double true_min_f1, double true_max_f2, double true_max_f1, double true_min_f2) {
    int n = Pareto.size();
    if (n < 2) return 1.0; // Worst case for single solutions

    // 1. Sort by the first objective (Time)
    std::sort(Pareto.begin(), Pareto.end(), [](const Solution& a, const Solution& b) {
        return a.f1 < b.f1;
    });

    // 2. Calculate Euclidean distances between consecutive solutions (di)
    std::vector<double> d;
    for (int i = 0; i < n - 1; ++i) {
        double dist = std::sqrt(std::pow(Pareto[i+1].f1 - Pareto[i].f1, 2) + 
                                std::pow(Pareto[i+1].f2 - Pareto[i].f2, 2));
        d.push_back(dist);
    }

    // 3. Calculate mean distance (d_bar)
    double d_bar = std::accumulate(d.begin(), d.end(), 0.0) / d.size();

    // 4. Calculate boundary distances (df and dl) to the global extremes
    double df = std::sqrt(std::pow(Pareto[0].f1 - true_min_f1, 2) + std::pow(Pareto[0].f2 - true_max_f2, 2));
    double dl = std::sqrt(std::pow(Pareto[n-1].f1 - true_max_f1, 2) + std::pow(Pareto[n-1].f2 - true_min_f2, 2));

    // 5. Calculate summation of absolute differences
    double sum_diff = 0;
    for (double val : d) {
        sum_diff += std::abs(val - d_bar);
    }

    // 6. Apply Delta Formula
    return (df + dl + sum_diff) / (df + dl + (n - 1) * d_bar);
}

int main() {
    // 1. Setup Base Variables
    std::string baseFolder = "Greedy"; 
    std::string fileName = "stations100vehicles20(2).txt";
    
    std::string inputPath = baseFolder + "/output/output_" + fileName;
    std::string targetDir = baseFolder + "/diversity_metric";
    std::string outputPath = targetDir + "/delta_" + fileName;

    // 2. Ensure target directory exists
    fs::create_directories(targetDir);

    std::ifstream inputFile(inputPath);
    if (!inputFile.is_open()) {
        std::cerr << "Error: Could not open " << inputPath << std::endl;
        return 1;
    }

    std::vector<std::vector<Solution>> all_runs;
    std::vector<Solution> current_run;
    std::string line;

    // Variables for Global Extremes
    double global_min_f1 = 1e18, global_max_f1 = -1e18;
    double global_min_f2 = 1e18, global_max_f2 = -1e18;

    // --- PASS 1: Parse all data to find dynamic extremes ---
    while (std::getline(inputFile, line)) {
        if (line.find("Execution") != std::string::npos && line.find("Pareto") != std::string::npos) {
            if (!current_run.empty()) all_runs.push_back(current_run);
            current_run.clear();
        } else if (line.find("Time") != std::string::npos && line.find("Cost") != std::string::npos) {
            Solution sol;
            size_t t_pos = line.find("Time") + 5;
            size_t c_pos = line.find("Cost") + 5;
            sol.f1 = std::stod(line.substr(t_pos, line.find('|') - t_pos));
            sol.f2 = std::stod(line.substr(c_pos));

            // Update Global Boundaries
            if (sol.f1 < global_min_f1) global_min_f1 = sol.f1;
            if (sol.f1 > global_max_f1) global_max_f1 = sol.f1;
            if (sol.f2 < global_min_f2) global_min_f2 = sol.f2;
            if (sol.f2 > global_max_f2) global_max_f2 = sol.f2;

            current_run.push_back(sol);
        }
    }
    if (!current_run.empty()) all_runs.push_back(current_run);

    // --- PASS 2: Calculate Delta for each run and output ---
    std::ofstream outputFile(outputPath, std::ios::app);
    std::vector<double> all_deltas;

    for (size_t i = 0; i < all_runs.size(); ++i) {
        // We use the global boundaries found in Pass 1 as the reference extremes
        double delta = calculate_delta(all_runs[i], global_min_f1, global_max_f2, global_max_f1, global_min_f2);
        all_deltas.push_back(delta);
        outputFile << "Execution " << (i + 1) << " Delta: " << std::fixed << std::setprecision(6) << delta << "\n";
    }

    if (!all_deltas.empty()) {
        double avg_delta = std::accumulate(all_deltas.begin(), all_deltas.end(), 0.0) / all_deltas.size();
        outputFile << "---------------------------------------------\n";
        outputFile << "Average Diversity Metric (15 Runs): " << avg_delta << "\n\n";
    }

    inputFile.close();
    outputFile.close();

    std::cout << "Diversity analysis complete. Results saved in " << targetDir << std::endl;
    return 0;
}