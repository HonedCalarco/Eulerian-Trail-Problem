// Graph builders for the experiments and test runs
// Connor Calarco - 11/25/2026 (buildTestGraph by Ian Binstock, moved out of hierholzer.cpp)

#include "generator.hpp"

#include <vector>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <random>

using namespace std;

// Random whole number from 0 to n - 1. Seed with srand() first.
int randomInt(int n) {
    return rand() % n;
}

/* [[ RANDOM EULERIAN MULTIGRAPH ]] */
// Start with a pool of candidate vertices and do a random walk of num_edges steps from the first candidate.
// Every step picks the next vertex out of all the candidates with equal weight (so self-loops and parallel edges happen),
// except the last step, which goes back to the first candidate 50% of the time.
// Every step adds an edge, then the candidates the walk never visited are trimmed off.
// The walk itself uses every edge once, so the graph is always connected and Eulerian (walk ended at the start)
// or semi-Eulerian (walk ended somewhere else).
Graph buildRandomEulerianGraph(int num_edges, bool& is_closed, int num_candidates) {
    // new_label[c] is the vertex number candidate c gets once it is visited, -1 until then
    vector<int> new_label(num_candidates, -1);
    int num_visited = 0;

    // the edges of the walk, edge i goes from walk_from[i] to walk_to[i]
    vector<int> walk_from;
    vector<int> walk_to;

    int current = 0;
    new_label[current] = num_visited;
    num_visited = num_visited + 1;

    /* [ RANDOM WALK ] */
    for (int step = 0; step < num_edges; step++) {
        int next = 0;
        bool last_step = (step == num_edges - 1);

        if (last_step == true && num_candidates > 1) {
            // 50% back to the start, otherwise any of the other candidates
            if (randomInt(2) == 0) {
                next = 0;
            } else {
                next = 1 + randomInt(num_candidates - 1);
            }
        } else {
            next = randomInt(num_candidates);
        }

        if (new_label[next] == -1) {
            new_label[next] = num_visited;
            num_visited = num_visited + 1;
        }

        walk_from.push_back(current);
        walk_to.push_back(next);
        current = next;
    }

    is_closed = (current == 0);

    /* [ TRIM AND SHUFFLE ] */
    // Only the visited candidates become vertices. Their numbers, the order the edges are added in and which way
    // round each edge is stored are all shuffled, so the adjacency lists don't just hand the algorithms the walk.
    // shuffle needs a random engine, seeded from rand() so srand() in main still fixes every graph
    mt19937 shuffle_engine(rand());

    vector<int> shuffled_label(num_visited);
    for (int i = 0; i < num_visited; i++) {
        shuffled_label[i] = i;
    }
    shuffle(shuffled_label.begin(), shuffled_label.end(), shuffle_engine);

    vector<int> edge_order(num_edges);
    for (int i = 0; i < num_edges; i++) {
        edge_order[i] = i;
    }
    shuffle(edge_order.begin(), edge_order.end(), shuffle_engine);

    Graph G(num_visited);
    for (int i = 0; i < num_edges; i++) {
        int k = edge_order[i];
        int u = shuffled_label[new_label[walk_from[k]]];
        int v = shuffled_label[new_label[walk_to[k]]];

        if (randomInt(2) == 0) {
            G.addEdge(u, v);
        } else {
            G.addEdge(v, u);
        }
    }

    return G;
}

// Overloaded helper function for calling buildRandomEulerianGraph with the default number of canidate vertex.
Graph buildRandomEulerianGraph(int num_edges, bool& is_closed) {
    int candidates = static_cast<int>(ceil(num_edges / 1.4));
    if (candidates < 1) {
        candidates = 1;
    }
    return buildRandomEulerianGraph(num_edges, is_closed, candidates);
}

/* [[ IAN'S TEST GRAPHS ]] */

// helper function
bool edgeAlreadyExists(Graph& G, int u, int v) {
    for (size_t i = 0; i < G.adjacency_list[u].size(); i++) {
        if (G.adjacency_list[u][i].neighbor == v) {
            return true;
        }
    }
    return false;
}

// Graph builder logic for test runs
Graph buildTestGraph(int num_vertices, int extra_triangles, bool make_semi_eulerian) {
    Graph G(num_vertices);

    // Start with a big ring of connected vertices, which ensures connectivity and even degrees (each vertex gets +2 connections)
    for (int i = 0; i < num_vertices; i++) {
        int next_node = (i + 1) % num_vertices;
        G.addEdge(i, next_node);
    }

    // Add triangles to increase the amount of connections while ensuring even degrees (3 vertices get +2 connections)
    int triangles_added = 0;
    int attempts = 0;
    int max_attempts = extra_triangles * 30; // failsafe

    while (triangles_added < extra_triangles && attempts < max_attempts) {
        attempts = attempts + 1;
        int a = rand() % num_vertices;
        int b = rand() % num_vertices;
        int c = rand() % num_vertices;

        // make sure it is a valid triangle
        if (a == b || b == c || a == c) continue;

        // make sure we don't create parallel edges
        if (edgeAlreadyExists(G, a, b) == false &&
            edgeAlreadyExists(G, b, c) == false &&
            edgeAlreadyExists(G, c, a) == false) {
            G.addEdge(a, b);
            G.addEdge(b, c);
            G.addEdge(c, a);
            triangles_added = triangles_added + 1;
        }
    }

    // If Semi-Eulerian, add an additional edge
    if (make_semi_eulerian == true && num_vertices >= 4) {
        for (int u = 0; u < num_vertices; u++) {
            int v = (u + 2) % num_vertices;
            if (edgeAlreadyExists(G, u, v) == false) {
                G.addEdge(u, v);
                break;
            }
        }
    }

    return G;
}
