#include <iostream>
#include <fstream>
#include <vector>
#include <random>
#include <ctime>

using namespace std;

/**
 * Generates 20 test cases for the MOEVRP problem.
 * Matches the format expected by the MOEVRP Solver in Canvas.
 */
void generate_input() {
    int num_test_cases=1;
    int n = 100;
    int v = 20;
    
    // Problem Parameters (Cap, Battery, Consumption)
    double vehicle_cap = 200.0;
    double battery_max = 100.0;
    double consumption_rate = 0.5;
    string filename = "stations" + to_string(n) + "vehicles" + to_string(v) + "(2).txt";
    ofstream fout(filename);

    if (!fout) {
        cerr << "Error: Could not create " << filename << endl;
        return;
    }

    // 1. Write the total number of cases at the top
    fout << num_test_cases << endl;

    for (int t = 0; t < num_test_cases; t++) {
        

        // 2. Write the header for this case:
        // Format: num_stations num_vehicles vehicle_capacity battery_max consumption_rate
        fout << n << " " << v << " " << vehicle_cap << " " << battery_max << " " << consumption_rate << endl;

        for (int i = 0; i < n; i++) {
            // 3. Write individual station data:
            // Format: id demand x y
            double demand = 10.0 + (rand() % 15);
            double x = (double)(rand() % 100);
            double y = (double)(rand() % 100);
            
            fout << i << " " << demand << " " << x << " " << y << endl;
        }
        
        // Spacer for readability
        fout << endl;
    }

    fout.close();
    cout << "Generated " << num_test_cases << " test cases in " << filename << endl;
}

int main() {
    // This generates the 'input_data.txt' file required by your Canvas code.
    srand(time(0));
    generate_input();
    return 0;
}