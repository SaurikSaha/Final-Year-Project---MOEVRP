#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <numeric>
#include <filesystem>

namespace fs = std::filesystem;

struct Solution {
    double time; // f1
    double cost; // f2
};

double calculate_hypervolume(std::vector<Solution>& run_set) {
    if (run_set.empty()) return 0.0;

    // 1. Sort solutions by the first objective (Time/f1) ascending
    std::sort(run_set.begin(), run_set.end(), [](const Solution& a, const Solution& b) {
        return a.time < b.time;
    });

    // 2. Define the Reference Point (r)
    // Formula: r_k = max(f_k) + epsilon. 
    // For consistency across 15 runs, you should ideally use a global max or a fixed large value.
    double r1 = 1000.0; // Slightly higher than your max Time (~955)
    double r2 = 300.0;  // Slightly higher than your max Cost (~274)

    // 3. Compute HV using the summation of non-overlapping rectangles
    double hv = 0.0;
    double last_f2 = r2; // f2(x0) = r2 as per formula

    for (const auto& sol : run_set) {
        hv += (r1 - sol.time) * (last_f2 - sol.cost);
        last_f2 = sol.cost;
    }

    return hv;
}

int main() {
    // 1. Setup Base Variables
    std::string baseFolder = "Greedy"; 
    std::string fileName = "stations100vehicles20(2).txt";
    
    // 2. Define the Input Path
    // Folder: SinglePoint/output/
    // Filename: output_stations100vehicles20.txt
    std::string inputPath = baseFolder + "/output/output_" + fileName;
    
    // 3. Define the Output Path
    // Folder: SinglePoint/spacing/
    // Filename: spacing_stations100vehicles20.txt
    std::string targetDir = baseFolder + "/hypervolume";
    std::string outputPath = targetDir + "/hv_" + fileName;

    // 4. Create the 'spacing' directory if it doesn't exist
    fs::create_directories(targetDir);

    std::ifstream inputFile(inputPath);
    std::ofstream outputFile(outputPath, std::ios::app);

    if (!inputFile.is_open()) return 1;

    std::vector<double> all_hvs;
    std::vector<Solution> current_run;
    std::string line;
    int exec_count = 0;

    while (std::getline(inputFile, line)) {
        if (line.find("Execution") != std::string::npos && line.find("Pareto") != std::string::npos) {
            if (!current_run.empty()) {
                double hv = abs(calculate_hypervolume(current_run));
                all_hvs.push_back(hv);
                outputFile << "Execution " << ++exec_count << " HV: " << std::fixed << std::setprecision(2) << hv << "\n";
                current_run.clear();
            }
        } else if (line.find("Time") != std::string::npos && line.find("Cost") != std::string::npos) {
            Solution sol;
            size_t t_pos = line.find("Time") + 5;
            size_t c_pos = line.find("Cost") + 5;
            sol.time = std::stod(line.substr(t_pos, line.find('|') - t_pos));
            sol.cost = std::stod(line.substr(c_pos));
            current_run.push_back(sol);
        }
    }

    // Process the final execution
    if (!current_run.empty()) {
        double hv = calculate_hypervolume(current_run);
        all_hvs.push_back(hv);
        outputFile << "Execution " << ++exec_count << " HV: " << hv << "\n";
    }

    // Calculate and print average
    if (!all_hvs.empty()) {
        double avg_hv = std::accumulate(all_hvs.begin(), all_hvs.end(), 0.0) / all_hvs.size();
        outputFile << "---------------------------------------------\n";
        outputFile << "Average Hypervolume for 15 Executions: " << avg_hv << "\n\n";
    }

    return 0;
}