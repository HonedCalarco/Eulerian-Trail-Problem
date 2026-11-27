// Experiment runner: times Fleury's and Hierholzer's algorithms on the same graphs
// Connor Calarco - 11/25/2026
//
// usage:
//   ./build/eulerian-trail test-runs           Ian's 20 test runs (ring + triangle graphs) on both algorithms
//   ./build/eulerian-trail edges [file.csv]    runtime vs. number of edges        (default results/edges.csv)
//   ./build/eulerian-trail density [file.csv]  runtime vs. number of candidates   (default results/density.csv)

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <chrono>
#include "math.h"
#include "stdlib.h"
#include <iomanip>
#include <filesystem>
#include <ranges>

#include "graph.hpp"
#include "generator.hpp"
#include "fleury.hpp"
#include "hierholzer.hpp"

using namespace std;

/* [ EXPERIMENT SETTINGS ] */
#define RANDOM_SEED 67
// random graphs generated for every data point
#define GRAPHS_PER_POINT 5
// fast runs are repeated until they add up to this much time, then averaged
#define MIN_TOTAL_MS 50.0

// Runtime vs. number of edges
#define EDGES_MIN 64
#define EDGES_MAX_HIERHOLZER 4194304
#define EDGES_MAX_FLEURY 65536

// Effect of density
#define DENSITY_EDGES 16384
#define DENSITY_CANDIDATES_MIN 1
#define DENSITY_CANDIDATES_MAX (4 * DENSITY_EDGES)

// Both algorithms take the same graph and starting vertex and return the trail as a list of vertices
typedef vector<int> (*TrailAlgorithm)(Graph& G, int start_vertex);

struct Algorithm {
    string name;
    TrailAlgorithm run;
};

const Algorithm FLEURY = {"fleury", findEulerianTrailFleury};
const Algorithm HIERHOLZER = {"hierholzer", findEulerianTrailHierholzer};

/* [ TIMING ] */
struct TimingResult {
    double ms_per_run;
    int repeats;
    bool valid;
};

// Times one algorithm on one graph. Only the algorithm is inside the timer: building the graph, finding the start vertex
// and checking the answer are not. Runs that finish faster than MIN_TOTAL_MS are repeated and averaged so the clock's
// resolution doesn't matter. The first run's answer is checked with verifyTrail().
TimingResult timeAlgorithm(Algorithm algorithm, Graph& G, int start_vertex) {
    TimingResult result;
    result.repeats = 0;
    result.valid = false;
    double total_ms = 0.0;

    while (result.repeats == 0 || total_ms < MIN_TOTAL_MS) {
        auto start_time = chrono::steady_clock::now();
        vector<int> trail = algorithm.run(G, start_vertex);
        auto end_time = chrono::steady_clock::now();

        chrono::duration<double, milli> elapsed = end_time - start_time;
        total_ms = total_ms + elapsed.count();
        result.repeats = result.repeats + 1;

        if (result.repeats == 1) {
            result.valid = verifyTrail(G, trail);
        }
    }

    result.ms_per_run = total_ms / result.repeats;
    return result;
}

/* [ OUTPUT ] */
void printTableHeader() {
    cout << left
              << setw(12) << "Algorithm"
              << setw(10) << "Edges"
              << setw(12) << "Candidates"
              << setw(10) << "Vertices"
              << setw(16) << "Graph Type"
              << setw(7)  << "Graph"
              << setw(14) << "Time (ms)"
              << "Valid?\n";
    cout << string(87, '-') << "\n";
}

void printTableRow(Algorithm algorithm, Graph& G, int candidates, bool is_closed, int graph_number, TimingResult timing) {
    cout << left
              << setw(12) << algorithm.name
              << setw(10) << G.num_edges
              << setw(12) << candidates
              << setw(10) << G.num_vertices
              << setw(16) << (is_closed ? "Eulerian" : "Semi-Eulerian")
              << setw(7)  << graph_number
              << setw(14) << fixed << setprecision(4) << timing.ms_per_run
              << (timing.valid ? "PASS" : "FAIL") << "\n";
    cout.flush();
}

void writeCsvHeader(ofstream& csv) {
    csv << "experiment,algorithm,edges,candidates,vertices,graph_type,graph,repeats,time_ms,valid\n";
}

void writeCsvRow(ofstream& csv, string experiment, Algorithm algorithm, Graph& G, int candidates,
                 bool is_closed, int graph_number, TimingResult timing) {
    csv << experiment << ","
        << algorithm.name << ","
        << G.num_edges << ","
        << candidates << ","
        << G.num_vertices << ","
        << (is_closed ? "eulerian" : "semi-eulerian") << ","
        << graph_number << ","
        << timing.repeats << ","
        << setprecision(9) << timing.ms_per_run << ","
        << (timing.valid ? 1 : 0) << "\n";
    csv.flush();
}

// Opens the CSV file, making its folder first if needed
bool openCsv(ofstream& csv, string path) {
    filesystem::path parent = filesystem::path(path).parent_path();
    if (parent.empty() == false) {
        filesystem::create_directories(parent);
    }
    csv.open(path);
    if (csv.is_open() == false) {
        cerr << "could not open " << path << "\n";
        return false;
    }
    return true;
}

/* [ DATA POINTS ] */
// Two values per doubling from low to high: low, low * sqrt(2), 2 * low, ... (always ends with high)
vector<int> geometricSteps(int low, int high) {
    vector<int> values;
    for (int k = 0; ; k++) {
        double x = low * pow(2.0, k / 2.0);
        if (x > high) {
            break;
        }
        int value = (int)llround(x);
        if (values.size() == 0 || values.back() != value) {
            values.push_back(value);
        }
    }
    if (values.size() == 0 || values.back() != high) {
        values.push_back(high);
    }
    return values;
}

// Builds GRAPHS_PER_POINT random graphs with this many edges and candidates and times each algorithm on every one.
// Returns false if any trail failed verification.
bool runDataPoint(ofstream& csv, string experiment, int num_edges, int num_candidates,
                  vector<Algorithm>& algorithms) {
    bool all_valid = true;

    for (int graph_number : views::iota(1, GRAPHS_PER_POINT + 1)) {
        bool is_closed = false;
        Graph G = buildRandomEulerianGraph(num_edges, is_closed, num_candidates);

        int start_vertex = getStartVertex(G);
        if (start_vertex == -1) {
            cerr << "generator made a graph with no Eulerian trail\n";
            return false;
        }

        for (const Algorithm& algorithm : algorithms) {
            TimingResult timing = timeAlgorithm(algorithm, G, start_vertex);
            printTableRow(algorithm, G, num_candidates, is_closed, graph_number, timing);
            writeCsvRow(csv, experiment, algorithm, G, num_candidates, is_closed, graph_number, timing);
            all_valid = all_valid && timing.valid;
        }
    }

    return all_valid;
}

/* [[ EXPERIMENT 1: RUNTIME VS. NUMBER OF EDGES ]] */
// x axis: E, y axis: runtime, candidates = ceil(E / 1.4). Fleury stops at a smaller E because it is O(E^2).
bool runEdgesExperiment(string csv_path) {
    ofstream csv;
    if (openCsv(csv, csv_path) == false) {
        return false;
    }
    writeCsvHeader(csv);
    printTableHeader();

    bool all_valid = true;
    vector<int> edge_counts = geometricSteps(EDGES_MIN, EDGES_MAX_HIERHOLZER);

    for (size_t i = 0; i < edge_counts.size(); i++) {
        int num_edges = edge_counts[i];

        vector<Algorithm> algorithms;
        if (num_edges <= EDGES_MAX_FLEURY) {
            algorithms.push_back(FLEURY);
        }
        algorithms.push_back(HIERHOLZER);

        // default candidate pool from the proposal, worked out here so the CSV can record it
        int num_candidates = static_cast<int>(ceil(num_edges / 1.4));
        if (num_candidates < 1) {
            num_candidates = 1;
        }

        if (runDataPoint(csv, "edges", num_edges, num_candidates, algorithms) == false) {
            all_valid = false;
        }
    }

    return all_valid;
}

/* [[ EXPERIMENT 2: EFFECT OF DENSITY ]] */
// Fixed E, x axis: number of candidate vertices, y axis: runtime.
// Few candidates gives a dense graph with lots of parallel edges and self-loops, many candidates gives a sparse one.
bool runDensityExperiment(string csv_path) {
    ofstream csv;
    if (openCsv(csv, csv_path) == false) {
        return false;
    }
    writeCsvHeader(csv);
    printTableHeader();

    bool all_valid = true;
    vector<int> candidate_counts = geometricSteps(DENSITY_CANDIDATES_MIN, DENSITY_CANDIDATES_MAX);
    vector<Algorithm> algorithms = {FLEURY, HIERHOLZER};

    for (size_t i = 0; i < candidate_counts.size(); i++) {
        if (runDataPoint(csv, "density", DENSITY_EDGES, candidate_counts[i], algorithms) == false) {
            all_valid = false;
        }
    }

    return all_valid;
}

/* [[ IAN'S TEST RUNS ]] */
// The original 20 runs from hierholzer.cpp, now on both algorithms
bool runTestRuns() {
    // Runs 1–10: 1k to 10k vertices (Eulerian)
    // Runs 11–20: 1k to 10k vertices (Semi-Eulerian)
    vector<int> vertex_counts = {
        1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000,
        1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000
    };

    // the triangle counts I settled on
    vector<int> triangle_counts = {
        800, 1600, 2400, 3200, 4000, 4800, 5600, 6400, 7200, 8000,
        800, 1600, 2400, 3200, 4000, 4800, 5600, 6400, 7200, 8000
    };

    vector<bool> semi_eulerian_flags = {
        false, false, false, false, false, false, false, false, false, false,
        true,  true,  true,  true,  true,  true,  true,  true,  true,  true
    };

    vector<Algorithm> algorithms = {FLEURY, HIERHOLZER};
    bool all_valid = true;

    // data column header
    cout << left
              << setw(6)  << "Run"
              << setw(12) << "Algorithm"
              << setw(10) << "Vertices"
              << setw(10) << "Edges"
              << setw(16) << "Graph Type"
              << setw(14) << "Time (ms)"
              << "Valid?\n";
    cout << string(76, '-') << "\n";

    for (size_t i = 0; i < vertex_counts.size(); i++) {
        int V = vertex_counts[i];
        int T = triangle_counts[i];
        bool is_semi = semi_eulerian_flags[i];

        Graph G = buildTestGraph(V, T, is_semi);

        int start_vertex = getStartVertex(G);
        if (start_vertex == -1) {
            cout << "No Eulerian trail exists.\n";
            all_valid = false;
            continue;
        }

        for (const Algorithm& algorithm : algorithms) {
            TimingResult timing = timeAlgorithm(algorithm, G, start_vertex);
            all_valid = all_valid && timing.valid;

            // test run outputs
            cout << left
                      << setw(6)  << (i + 1)
                      << setw(12) << algorithm.name
                      << setw(10) << G.num_vertices
                      << setw(10) << G.num_edges
                      << setw(16) << (is_semi ? "Semi-Eulerian" : "Eulerian")
                      << setw(14) << fixed << setprecision(2) << timing.ms_per_run
                      << (timing.valid ? "PASS" : "FAIL") << "\n";
        }
    }

    return all_valid;
}

void printUsage() {
    cout << "usage:\n"
              << "  eulerian-trail test-runs           Ian's 20 test runs on both algorithms\n"
              << "  eulerian-trail edges [file.csv]    runtime vs. number of edges (default results/edges.csv)\n"
              << "  eulerian-trail density [file.csv]  runtime vs. number of candidates at E = "
              << DENSITY_EDGES << " (default results/density.csv)\n";
}

int main(int argc, char** argv) {
    // consistent seed value for our test runs
    srand(RANDOM_SEED);

    if (argc < 2) {
        printUsage();
        return 0;
    }

    string mode = argv[1];
    bool all_valid = false;

    if (mode == "test-runs") {
        all_valid = runTestRuns();
    } else if (mode == "edges") {
        all_valid = runEdgesExperiment(argc > 2 ? argv[2] : "results/edges.csv");
    } else if (mode == "density") {
        all_valid = runDensityExperiment(argc > 2 ? argv[2] : "results/density.csv");
    } else {
        printUsage();
        return 1;
    }

    if (all_valid == false) {
        cerr << "at least one run failed\n";
        return 1;
    }
    return 0;
}
