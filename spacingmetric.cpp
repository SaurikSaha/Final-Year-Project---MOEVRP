#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <cmath>
#include <numeric>
#include <algorithm>
#include <iomanip>
#include <filesystem>

namespace fs = std::filesystem;

struct Solution {
    double time;
    double cost;
};

double calculate_spacing(const std::vector<Solution>& pareto_set) {
    if (pareto_set.size() < 2) return 0.0;

    int n = pareto_set.size();
    std::vector<double> d(n);

    // 1. Calculate di: Minimum Manhattan distance to any other solution
    for (int i = 0; i < n; ++i) {
        double min_dist = std::numeric_limits<double>::max();
        for (int j = 0; j < n; ++j) {
            if (i == j) continue;
            // Manhattan distance in objective space
            double dist = std::abs(pareto_set[i].time - pareto_set[j].time) + 
                          std::abs(pareto_set[i].cost - pareto_set[j].cost);
            if (dist < min_dist) min_dist = dist;
        }
        d[i] = min_dist;
    }

    // 2. Calculate average distance (d_bar)
    double d_bar = std::accumulate(d.begin(), d.end(), 0.0) / n;

    // 3. Calculate Spacing (S)
    double sum_sq_diff = 0;
    for (double val : d) {
        sum_sq_diff += std::pow(d_bar - val, 2);
    }
    
    return std::sqrt(sum_sq_diff / (n - 1));
}

int main() {
    // 1. Setup Base Variables
    std::string baseFolder = "SinglePoint"; 
    std::string fileName = "stations10vehicles5(2).txt";
    
    // 2. Define the Input Path
    // Folder: SinglePoint/output/
    // Filename: output_stations100vehicles20.txt
    std::string inputPath = baseFolder + "/output/output_" + fileName;
    
    // 3. Define the Output Path
    // Folder: SinglePoint/spacing/
    // Filename: spacing_stations100vehicles20.txt
    std::string targetDir = baseFolder + "/spacing";
    std::string outputPath = targetDir + "/spacing_" + fileName;

    // 4. Create the 'spacing' directory if it doesn't exist
    fs::create_directories(targetDir);

    std::ifstream inputFile(inputPath);
    std::ofstream outputFile(outputPath, std::ios::app);

    if (!inputFile.is_open()) {
        std::cerr << "Error: Could not find " << inputPath << ". Check the folder name." << std::endl;
        return 1;
    }

    std::string line;
    std::vector<double> all_spacings;
    std::vector<Solution> current_set;
    int exec_count = 0;

    while (std::getline(inputFile, line)) {
        // Parsing logic for "Execution X Pareto Optimal Solutions"
        if (line.find("Execution") != std::string::npos && line.find("Pareto") != std::string::npos) {
            if (!current_set.empty()) {
                all_spacings.push_back(calculate_spacing(current_set));
                outputFile << "Execution " << ++exec_count << " Spacing: " << all_spacings.back() << "\n";
                current_set.clear();
            }
        } 
        // Extracting Time and Cost values from the file [cite: 1, 2, 3]
        else if (line.find("Time") != std::string::npos && line.find("Cost") != std::string::npos) {
            Solution sol;
            try {
                size_t t_pos = line.find("Time") + 5;
                size_t c_pos = line.find("Cost") + 5;
                sol.time = std::stod(line.substr(t_pos, line.find('|') - t_pos));
                sol.cost = std::stod(line.substr(c_pos));
                current_set.push_back(sol);
            } catch (...) { continue; } // Handle malformed lines
        }
    }

    // Process final set and calculate average
    if (!current_set.empty()) {
        all_spacings.push_back(calculate_spacing(current_set));
        outputFile << "Execution " << ++exec_count << " Spacing: " << all_spacings.back() << "\n";
    }

    if (!all_spacings.empty()) {
        double avg = std::accumulate(all_spacings.begin(), all_spacings.end(), 0.0) / all_spacings.size();
        outputFile << "---------------------------------------------\n";
        outputFile << "Average Spacing (15 Executions): " << avg << "\n\n";
    }

    std::cout << "Success! Results written to: " << outputPath << std::endl;
    return 0;
}