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
    double time;
    double cost;
};

double calculate_sm2(std::vector<Solution>& run_set) {
    int N = run_set.size();
    if (N < 2) return 0.0;

    // 1. Sort solutions by one objective (e.g., Time) to find neighbors
    std::sort(run_set.begin(), run_set.end(), [](const Solution& a, const Solution& b) {
        return a.time < b.time;
    });

    // 2. Calculate distances between neighboring solutions
    std::vector<double> d;
    for (int i = 0; i < N - 1; ++i) {
        // Euclidean distance between neighbors in objective space
        double dist = std::sqrt(std::pow(run_set[i+1].time - run_set[i].time, 2) + 
                                std::pow(run_set[i+1].cost - run_set[i].cost, 2));
        d.push_back(dist);
    }

    // 3. Calculate mean of these distances (d_bar)
    double d_bar = std::accumulate(d.begin(), d.end(), 0.0) / (N - 1);

    // 4. Calculate SM2 using the summation formula
    double sum_diff = 0.0;
    for (double val : d) {
        sum_diff += std::abs(val - d_bar);
    }

    return sum_diff / ((N - 1) * d_bar);
}

int main() {
    // Setup Base Variables
    std::string baseFolder = "SinglePoint"; 
    std::string fileName = "stations10vehicles5(2).txt";
    
    std::string inputPath = baseFolder + "/output/output_" + fileName;
    std::string targetDir = baseFolder + "/spreadmetric2"; // Storing in same spread folder as SM1
    std::string outputPath = targetDir + "/sm2_" + fileName;

    fs::create_directories(targetDir);

    std::ifstream inputFile(inputPath);
    std::ofstream outputFile(outputPath, std::ios::app);

    if (!inputFile.is_open()) return 1;

    std::vector<double> all_sm2s;
    std::vector<Solution> current_run;
    std::string line;
    int exec_count = 0;

    while (std::getline(inputFile, line)) {
        if (line.find("Execution") != std::string::npos && line.find("Pareto") != std::string::npos) {
            if (!current_run.empty()) {
                double sm2 = calculate_sm2(current_run);
                all_sm2s.push_back(sm2);
                outputFile << "Execution " << ++exec_count << " SM2: " << std::fixed << std::setprecision(6) << sm2 << "\n";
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

    // Process final execution
    if (!current_run.empty()) {
        double sm2 = calculate_sm2(current_run);
        all_sm2s.push_back(sm2);
        outputFile << "Execution " << ++exec_count << " SM2: " << sm2 << "\n";
    }

    if (!all_sm2s.empty()) {
        double avg_sm2 = std::accumulate(all_sm2s.begin(), all_sm2s.end(), 0.0) / all_sm2s.size();
        outputFile << "---------------------------------------------\n";
        outputFile << "Average Spread Metric 2 (15 Runs): " << avg_sm2 << "\n\n";
    }

    std::cout << "SM2 analysis saved to " << outputPath << std::endl;
    return 0;
}