#include <iostream>
#include <vector>
#include <algorithm>
#include <random>
#include <cmath>
#include <numeric>
#include <string>
#include <fstream>
#include <filesystem>
#include <set>
#include <chrono>

using namespace std;
namespace fs = std::filesystem;

struct Parameters {
    int num_stations;
    int num_vehicles;
    double vehicle_capacity;
    double battery_max;
    double battery_min = 10.0;
    double consumption_rate; 
    double speed = 1.0;
    double fast_charge_cost_rate = 2.5; 
    double fast_charge_time = 5.0;      
    int num_iterations = 100; // Number of greedy attempts to find different solutions
};

struct Station {
    int id;
    double demand;
    double x, y;
};

struct Solution {
    double time;
    double cost;
    
    // For sorting and uniqueness in a set
    bool operator<(const Solution& other) const {
        if (time != other.time) return time < other.time;
        return cost < other.cost;
    }
};

class Greedy_MOEVRP_Solver {
private:
    Parameters params;
    vector<Station> stations; 
    vector<vector<double>> dist_matrix;
    vector<double> depot_dist;
    mt19937 rng;

public:
    double total_avg_time = 0.0, total_avg_cost = 0.0;
    int cases_processed = 0;

    Greedy_MOEVRP_Solver(Parameters p, const vector<Station>& s_list) : params(p), stations(s_list) {
        random_device rd;
        rng.seed(rd());
        calculate_matrices();
    }

    void calculate_matrices() {
        int n = stations.size();
        dist_matrix.assign(n, vector<double>(n, 0.0));
        depot_dist.assign(n, 0.0);
        for (int i = 0; i < n; i++) {
            depot_dist[i] = hypot(stations[i].x, stations[i].y);
            for (int j = 0; j < n; j++) {
                dist_matrix[i][j] = hypot(stations[i].x - stations[j].x, stations[i].y - stations[j].y);
            }
        }
    }

    Solution run_single_greedy() {
        vector<int> assignment(params.num_stations);
        vector<double> current_loads(params.num_vehicles, 0.0);
        
        // Randomized Assignment
        for (int i = 0; i < params.num_stations; i++) {
            vector<int> valid_vehicles;
            for (int v = 0; v < params.num_vehicles; v++) {
                if (current_loads[v] + stations[i].demand <= params.vehicle_capacity) {
                    valid_vehicles.push_back(v);
                }
            }
            
            if (valid_vehicles.empty()) {
                assignment[i] = rng() % params.num_vehicles; // Fallback
            } else {
                // Randomly pick from available vehicles to create diversity
                const int K = 5;

                // If no feasible vehicle → fallback
                if (valid_vehicles.empty()) {
                    assignment[i] = rng() % params.num_vehicles;
                } else {
                    // Compute score for each feasible vehicle
                    vector<pair<double, int>> scored; // {score, vehicle}

                    for (int v : valid_vehicles) {
                        // Simple heuristic score:
                        // distance from depot + current load (you can improve this later)
                        double score = depot_dist[i] + current_loads[v];

                        scored.push_back({score, v});
                    }

                    // Sort by best score (ascending)
                    sort(scored.begin(), scored.end());

                    // Take top-k candidates
                    int limit = min(K, (int)scored.size());

                    uniform_int_distribution<int> dist(0, limit - 1);
                    int chosen_v = scored[dist(rng)].second;

                    assignment[i] = chosen_v;
                    current_loads[chosen_v] += stations[i].demand;
                }
            }
        }

        double total_time = 0, total_cost = 0;
        double usable_bat = params.battery_max - params.battery_min;

        for (int v = 0; v < params.num_vehicles; v++) {
            vector<int> route;
            for (int s = 0; s < params.num_stations; s++) {
                if (assignment[s] == v) route.push_back(s);
            }
            if (route.empty()) continue;

            // Nearest Neighbor heuristic for sequencing
            vector<int> path;
            int curr = route[0]; path.push_back(curr);
            route.erase(route.begin());
            while (!route.empty()) {
                auto it = min_element(route.begin(), route.end(), [&](int a, int b) {
                    return dist_matrix[curr][a] < dist_matrix[curr][b];
                });
                curr = *it; path.push_back(curr);
                route.erase(it);
            }

            double d = depot_dist[path[0]];
            for (size_t i = 0; i < path.size() - 1; i++) d += dist_matrix[path[i]][path[i+1]];
            d += depot_dist[path.back()];

            double energy = d * params.consumption_rate;
            if (energy > usable_bat) {
                total_cost += (energy - usable_bat) * params.fast_charge_cost_rate;
                total_time += params.fast_charge_time;
            }
            total_time += (d / params.speed);
        }
        return {total_time, total_cost};
    }

    void run(int case_num, ostream& out) {
        auto start = chrono::high_resolution_clock::now();
        vector<Solution> all_solutions;

        // Generate multiple solutions
        for (int i = 0; i < params.num_iterations; i++) {
            all_solutions.push_back(run_single_greedy());
        }

        // Pareto Filtering (Non-Dominated Sort)
        vector<Solution> pareto_front;
        for (const auto& p : all_solutions) {
            bool dominated = false;
            for (const auto& q : all_solutions) {
                if ((q.time <= p.time && q.cost <= p.cost) && (q.time < p.time || q.cost < p.cost)) {
                    dominated = true;
                    break;
                }
            }
            if (!dominated) {
                // Ensure uniqueness
                if (find_if(pareto_front.begin(), pareto_front.end(), [&](const Solution& s){
                    return s.time == p.time && s.cost == p.cost;
                }) == pareto_front.end()) {
                    pareto_front.push_back(p);
                }
            }
        }
        sort(pareto_front.begin(), pareto_front.end());

        // Output Formatting
        cout << "Execution " << case_num << " Pareto Optimal Solutions:" << endl;
        out << "Execution " << case_num << " Pareto Optimal Solutions:" << endl;
        
        double sum_t = 0, sum_c = 0;
        for (int i = 0; i < (int)pareto_front.size(); i++) {
            string line = "  Sol " + to_string(i + 1) + ": Time " + to_string((int)pareto_front[i].time) + " | Cost " + to_string((int)pareto_front[i].cost);
            cout << line << endl;
            out << line << endl;
            sum_t += pareto_front[i].time;
            sum_c += pareto_front[i].cost;
        }

        if (!pareto_front.empty()) {
            total_avg_time += (sum_t / pareto_front.size());
            total_avg_cost += (sum_c / pareto_front.size());
            cases_processed++;
        }

        auto end = chrono::high_resolution_clock::now();
        auto duration = chrono::duration_cast<chrono::milliseconds>(end - start);
        string execTime = "Execution time: " + to_string(duration.count()) + " ms";
        cout << execTime << endl;
        out << execTime << endl;
    }
};

int main() {
    string input_filename = "stations10vehicles5.txt";
    ifstream fin(input_filename);
    if (!fin) return 1;

    string target_dir = "Greedyk/output";
    fs::create_directories(target_dir);
    ofstream fout(target_dir + "/output_" + input_filename, std::ios::app);
    
    int total_cases; 
    fin >> total_cases;
    
    double master_time = 0, master_cost = 0;
    int total_processed = 0;

    for (int i = 1; i <= total_cases; i++) {
        Parameters p;
        if (!(fin >> p.num_stations >> p.num_vehicles >> p.vehicle_capacity >> p.battery_max >> p.consumption_rate)) break;
        
        vector<Station> stations;
        for (int s = 0; s < p.num_stations; s++) {
            Station st;
            if (!(fin >> st.id >> st.demand >> st.x >> st.y)) {
                string junk; fin.clear(); fin >> junk >> st.demand >> st.x >> st.y; st.id = s;
            }
            stations.push_back(st);
        }

        Greedy_MOEVRP_Solver solver(p, stations);
        solver.run(i, fout);
        
        master_time += solver.total_avg_time;
        master_cost += solver.total_avg_cost;
        total_processed++;

        cout << "---------------------------------------------" << endl;
        fout << "---------------------------------------------" << endl;
    }

    return 0;
}