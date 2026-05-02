#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>
#include <iomanip>
#include <numeric>
#include <filesystem>

namespace fs = std::filesystem;

// The NPS is simply the cardinality of the Pareto set: NPS = |P|
struct Solution {
    double time;
    double cost;
};

int main() {
    // 1. Setup Base Variables
    std::string baseFolder = "SinglePoint"; 
    std::string fileName = "stations10vehicles5(2).txt";
    
    std::string inputPath = baseFolder + "/output/output_" + fileName;
    std::string targetDir = baseFolder + "/nps";
    std::string outputPath = targetDir + "/nps_" + fileName;

    // 2. Create the 'nps' directory if it doesn't exist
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

    std::vector<int> all_nps;
    std::vector<Solution> current_run;
    std::string line;
    int exec_count = 0;

    while (std::getline(inputFile, line)) {
        if (line.find("Execution") != std::string::npos && line.find("Pareto") != std::string::npos) {
            if (!current_run.empty()) {
                int nps = current_run.size(); // NPS = |P|
                all_nps.push_back(nps);
                outputFile << "Execution " << ++exec_count << " NPS: " << nps << "\n";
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

    // Capture the final execution
    if (!current_run.empty()) {
        int nps = current_run.size();
        all_nps.push_back(nps);
        outputFile << "Execution " << ++exec_count << " NPS: " << nps << "\n";
    }

    // 3. Statistical Reporting: Mean NPS +/- Standard Deviation
    if (!all_nps.empty()) {
        double sum = std::accumulate(all_nps.begin(), all_nps.end(), 0.0);
        double mean = sum / all_nps.size();

        double sq_sum = 0.0;
        for(int n : all_nps) {
            sq_sum += std::pow(n - mean, 2);
        }
        double stdev = std::sqrt(sq_sum / all_nps.size());

        outputFile << "---------------------------------------------\n";
        outputFile << "Mean NPS: " << std::fixed << std::setprecision(2) << mean << "\n";
        outputFile << "Standard Deviation: " << stdev << "\n";
        outputFile << "Final Report: " << mean << " +/- " << stdev << "\n\n";
    }

    std::cout << "NPS analysis complete. Results saved in " << targetDir << std::endl;
    return 0;
}