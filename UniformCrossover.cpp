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
    int population_size = 100; 
    int num_generations = 50;
    double fast_charge_cost_rate = 2.5; 
    double fast_charge_time = 5.0;      
    double crossover_prob = 0.9;
    double mutation_prob = 0.2;
};

struct Station {
    int id;
    double demand;
    double x, y;
};

struct Individual {
    vector<int> chromosome; 
    vector<double> objectives; 
    int rank = 0;                  
    double crowding_distance = 0.0;

    bool operator<(const Individual& other) const {
        return this->chromosome < other.chromosome;
    }
};

class MOEVRP_Solver {
private:
    Parameters params;
    vector<Station> stations; 
    vector<vector<double>> dist_matrix;
    vector<double> depot_dist;
    mt19937 rng;

public:
    double total_avg_time = 0.0, total_avg_cost = 0.0;
    int cases_processed = 0;

    MOEVRP_Solver(Parameters p, const vector<Station>& s_list) : params(p), stations(s_list) {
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

    bool is_valid(const vector<int>& chromo) {
        vector<double> loads(params.num_vehicles, 0.0);
        for (int i = 0; i < (int)chromo.size(); i++) {
            loads[chromo[i]] += stations[i].demand;
            if (loads[chromo[i]] > params.vehicle_capacity) return false;
        }
        return true;
    }

    void calculate_objectives(Individual& ind) {
        double total_time = 0;
        double total_cost = 0;
        double usable_bat = params.battery_max - params.battery_min;

        for (int v = 0; v < params.num_vehicles; v++) {
            vector<int> route;
            for (int s = 0; s < (int)ind.chromosome.size(); s++) {
                if (ind.chromosome[s] == v) route.push_back(s);
            }
            if (route.empty()) continue;

            vector<int> path;
            int curr = route[0];
            path.push_back(curr);
            route.erase(route.begin());
            while (!route.empty()) {
                auto it = min_element(route.begin(), route.end(), [&](int a, int b) {
                    return dist_matrix[curr][a] < dist_matrix[curr][b];
                });
                curr = *it;
                path.push_back(curr);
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
        ind.objectives = {total_time, total_cost};
    }

    Individual crossover(const Individual& p1, const Individual& p2) {
        int n = params.num_stations;
        uniform_real_distribution<double> dist(0.0, 1.0);
        for (int attempt = 0; attempt < 10; attempt++) {
            vector<int> child_c(n);
            
            for (int i = 0; i < n; i++) {
                if (dist(rng) < 0.5) {
                    child_c[i] = p1.chromosome[i];
                } else {
                    child_c[i] = p2.chromosome[i];
                }
            }
    
            if (is_valid(child_c)) {
                Individual child;
                child.chromosome = child_c;
                calculate_objectives(child);
                return child;
            }
        }
        return p1; 
    }

    Individual mutate(Individual ind) {
        int n = params.num_stations;
        vector<int> indices(n);
        iota(indices.begin(), indices.end(), 0);
        shuffle(indices.begin(), indices.end(), rng);
        for (int idx : indices) {
            int original_v = ind.chromosome[idx];
            vector<int> v_options(params.num_vehicles);
            iota(v_options.begin(), v_options.end(), 0);
            shuffle(v_options.begin(), v_options.end(), rng);
            for (int v : v_options) {
                if (v == original_v) continue;
                ind.chromosome[idx] = v;
                if (is_valid(ind.chromosome)) {
                    calculate_objectives(ind);
                    return ind;
                }
            }
            ind.chromosome[idx] = original_v;
        }
        return ind;
    }

    bool dominates(const Individual& p, const Individual& q) {
        bool better = false;
        for (int i = 0; i < 2; i++) {
            if (p.objectives[i] > q.objectives[i]) return false;
            if (p.objectives[i] < q.objectives[i]) better = true;
        }
        return better;
    }

    vector<vector<int>> fast_non_dominated_sort(vector<Individual>& P) {
        int size = P.size();
        vector<vector<int>> S(size);
        vector<int> n(size, 0);
        vector<vector<int>> fronts(1);
        for (int i = 0; i < size; i++) {
            for (int j = 0; j < size; j++) {
                if (dominates(P[i], P[j])) S[i].push_back(j);
                else if (dominates(P[j], P[i])) n[i]++;
            }
            if (n[i] == 0) { P[i].rank = 1; fronts[0].push_back(i); }
        }
        int i = 0;
        while (!fronts[i].empty()) {
            vector<int> next_f;
            for (int p_idx : fronts[i]) {
                for (int q_idx : S[p_idx]) {
                    n[q_idx]--;
                    if (n[q_idx] == 0) { P[q_idx].rank = i + 2; next_f.push_back(q_idx); }
                }
            }
            i++;
            fronts.push_back(next_f);
        }
        return fronts;
    }

    void calculate_crowding(vector<Individual>& front) {
        int n = front.size();
        if (n <= 2) { for(auto& ind : front) ind.crowding_distance = 1e9; return; }
        for(auto& ind : front) ind.crowding_distance = 0;
        for (int m = 0; m < 2; m++) {
            sort(front.begin(), front.end(), [&](const Individual& a, const Individual& b) {
                return a.objectives[m] < b.objectives[m];
            });
            front[0].crowding_distance = 1e9; front[n-1].crowding_distance = 1e9;
            double range = front[n-1].objectives[m] - front[0].objectives[m];
            if (range == 0) continue;
            for (int i = 1; i < n - 1; i++) front[i].crowding_distance += (front[i+1].objectives[m] - front[i-1].objectives[m]) / range;
        }
    }

    void run(int case_num, ostream& out) {
        auto start = std::chrono::high_resolution_clock::now();
        vector<Individual> pop;
        while(pop.size() < (size_t)params.population_size) {
            vector<int> c(params.num_stations);
            for(int i=0; i<params.num_stations; i++) c[i] = rng() % params.num_vehicles;
            if(is_valid(c)) { Individual ind; ind.chromosome=c; calculate_objectives(ind); pop.push_back(ind); }
        }


        for (int g = 0; g < params.num_generations; g++) {
            vector<Individual> offspring;
            
            while (offspring.size() < (size_t)params.population_size) {
                // --- SELECTION ---
                int i1 = rng()%pop.size(), i2 = rng()%pop.size();
                Individual p1 = (pop[i1].rank < pop[i2].rank) ? pop[i1] : pop[i2];
        
                int i3 = rng()%pop.size(), i4 = rng()%pop.size();
                Individual p2 = (pop[i3].rank < pop[i4].rank) ? pop[i3] : pop[i4];
        
                // Create a distribution to roll between 0.0 and 1.0
                uniform_real_distribution<double> dist(0.0, 1.0);
                Individual child;
        
                // --- CROSSOVER PROBABILITY ---
                if (dist(rng) < params.crossover_prob) {
                    // Perform crossover if roll is successful
                    child = crossover(p1, p2);
                } else {
                    // Otherwise, clone one parent directly (preserves good genes)
                    child = p1; 
                }
        
                // --- MUTATION PROBABILITY ---
                if (dist(rng) < params.mutation_prob) {
                    // Only mutate if roll is successful
                    child = mutate(child);
                }
        
                offspring.push_back(child);
            }
        
            // --- SURVIVAL OF THE FITTEST (Remains the same) ---
            pop.insert(pop.end(), offspring.begin(), offspring.end());
            auto fronts = fast_non_dominated_sort(pop);
            vector<Individual> next_pop;
        
            for (auto& f_indices : fronts) {
                if (f_indices.empty()) continue;
                
                vector<Individual> f;
                for (int idx : f_indices) f.push_back(pop[idx]);
                
                calculate_crowding(f);
                
                if (next_pop.size() + f.size() <= (size_t)params.population_size) {
                    next_pop.insert(next_pop.end(), f.begin(), f.end());
                } else {
                    sort(f.begin(), f.end(), [](const Individual& a, const Individual& b) { 
                        return a.crowding_distance > b.crowding_distance; 
                    });
                    for (int i = 0; i < (int)(params.population_size - next_pop.size()); i++) {
                        next_pop.push_back(f[i]);
                    }
                    break;
                }
            }
            pop = next_pop;
        }

        auto fronts = fast_non_dominated_sort(pop);
        set<pair<double, double>> unique_solutions;
        double sum_t = 0, sum_c = 0;

        cout << "Execution " << case_num << " Pareto Optimal Solutions:" << endl;
        out << "Execution " << case_num << " Pareto Optimal Solutions:" << endl;
        int solution=1;
        for (int idx : fronts[0]) {
            pair<double, double> obj = {pop[idx].objectives[0], pop[idx].objectives[1]};
            if (unique_solutions.insert(obj).second) {
                string line = "  Sol "+to_string(solution)+": Time " + to_string((int)obj.first) + " | Cost " + to_string((int)obj.second);
                cout << line << endl;
                out << line << endl;
                sum_t += obj.first; sum_c += obj.second;
                solution++;
            }
        }

        if (!unique_solutions.empty()) {
            double avg_t = sum_t / unique_solutions.size();
            double avg_c = sum_c / unique_solutions.size();
            total_avg_time += avg_t; total_avg_cost += avg_c; cases_processed++;
            string stats = "Avg for Execution " + to_string(case_num) + ": Time " + to_string(avg_t) + " | Cost " + to_string(avg_c);
            // cout << stats << endl; out << stats << endl;
        }
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        string execTime="Execution time: " + to_string(duration.count()) + " ms";
        cout << execTime << endl; out << execTime << endl;
    }
};

int main() {
    string input_filename = "stations100vehicles20.txt";
    ifstream fin(input_filename);
    if(!fin) return 1;

    // 1. Define the nested directory path
    string target_dir = "Uniform/output";

    // 2. Create the full directory tree (creates SinglePoint AND output)
    fs::create_directories(target_dir);

    // 3. Construct the path: SinglePoint/output/stations100vehicles20.txt
    // We use the original input_filename without the "output_" prefix
    ofstream fout(target_dir + "/output_" + input_filename, std::ios::app);
    
    int total_cases; fin >> total_cases;
    Parameters global_p; // Used for global stats tracking
    MOEVRP_Solver master_solver(global_p, {}); 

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
        MOEVRP_Solver solver(p, stations);
        solver.run(i, fout);
        master_solver.total_avg_time += solver.total_avg_time;
        master_solver.total_avg_cost += solver.total_avg_cost;
        master_solver.cases_processed++;
        cout << "---------------------------------------------" << endl;
        fout << "---------------------------------------------" << endl;
    }

    string finalStat = "Final average of all executions: Time " + to_string(master_solver.total_avg_time / master_solver.cases_processed) + 
                       " | Cost " + to_string(master_solver.total_avg_cost / master_solver.cases_processed);
    // cout << finalStat << endl; fout << finalStat << endl;
    return 0;
}