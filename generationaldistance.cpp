#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <iomanip>
#include <filesystem>

namespace fs = std::filesystem;

struct Solution {
    double time;
    double cost;
};

// Helper to check if sol1 dominates sol2
bool dominates(const Solution& s1, const Solution& s2) {
    return (s1.time <= s2.time && s1.cost <= s2.cost) && (s1.time < s2.time || s1.cost < s2.cost);
}

// Extract non-dominated solutions from a combined set to form the Reference Front
std::vector<Solution> get_reference_front(std::vector<Solution>& combined) {
    std::vector<Solution> ref;
    for (const auto& s1 : combined) {
        bool is_dominated = false;
        for (const auto& s2 : combined) {
            if (dominates(s2, s1)) {
                is_dominated = true;
                break;
            }
        }
        if (!is_dominated) {
            // Avoid adding exact duplicates to the reference front
            auto it = std::find_if(ref.begin(), ref.end(), [&](const Solution& r) {
                return r.time == s1.time && r.cost == s1.cost;
            });
            if (it == ref.end()) ref.push_back(s1);
        }
    }
    return ref;
}

double calculate_gd(const std::vector<Solution>& run_set, const std::vector<Solution>& ref_front) {
    if (run_set.empty() || ref_front.empty()) return 0.0;
    
    double sum_sq_dist = 0;
    for (const auto& s : run_set) {
        double min_sq_dist = std::numeric_limits<double>::max();
        for (const auto& ref : ref_front) {
            // Euclidean distance squared: (x1-x2)^2 + (y1-y2)^2
            double d_sq = std::pow(s.time - ref.time, 2) + std::pow(s.cost - ref.cost, 2);
            if (d_sq < min_sq_dist) min_sq_dist = d_sq;
        }
        sum_sq_dist += min_sq_dist; // This is d_i^2 in the formula
    }
    
    // Formula: (1/N) * sqrt(sum(d_i^2))
    return (1.0 / run_set.size()) * std::sqrt(sum_sq_dist);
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
    std::string targetDir = baseFolder + "/generational_distance";
    std::string outputPath = targetDir + "/gd_" + fileName;

    // 4. Create the 'spacing' directory if it doesn't exist
    fs::create_directories(targetDir);

    std::ifstream inputFile(inputPath);
    std::ofstream outputFile(outputPath, std::ios::app);
    
    if (!inputFile.is_open()) return 1;

    std::vector<std::vector<Solution>> all_runs;
    std::vector<Solution> current_run;
    std::vector<Solution> global_combined;
    std::string line;

    // --- PASS 1: Extract all data ---
    while (std::getline(inputFile, line)) {
        if (line.find("Execution") != std::string::npos && line.find("Pareto") != std::string::npos) {
            if (!current_run.empty()) {
                all_runs.push_back(current_run);
                global_combined.insert(global_combined.end(), current_run.begin(), current_run.end());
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
    if (!current_run.empty()) {
        all_runs.push_back(current_run);
        global_combined.insert(global_combined.end(), current_run.begin(), current_run.end());
    }

    // --- PASS 2: Construct Reference Front and Calculate GD ---
    std::vector<Solution> reference_front = get_reference_front(global_combined);
    
    double total_gd = 0;

    for (size_t i = 0; i < all_runs.size(); ++i) {
        double gd = calculate_gd(all_runs[i], reference_front);
        total_gd += gd;
        outputFile << "Execution " << (i + 1) << " GD: " << std::fixed << std::setprecision(6) << gd << "\n";
    }

    if (!all_runs.empty()) {
        outputFile << "---------------------------------------------\n";
        outputFile << "Average GD for " << all_runs.size() << " Executions: " << (total_gd / all_runs.size()) << "\n\n";
    }

    std::cout << "GD Analysis complete. Reference front size: " << reference_front.size() << std::endl;
    return 0;
}