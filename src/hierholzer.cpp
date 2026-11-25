// Hierholzer Algorithm code and test runs
// Ian Binstock - 11/25/2026

#include <iostream>
#include <vector>
#include <algorithm> // std::reverse
#include <chrono> // std::chrono::duration, std::chrono::high_resolution_clock
#include <cstdlib> // rand(), srand()
#include <iomanip> // std::setw

struct Edge {
    int neighbor; // the vertex reached after traversing this edge
    int edge_id;
};

class Graph {
public:
    int num_vertices;
    int num_edges;
    // Adjacency list for each vertex
    std::vector<std::vector<Edge>> adjacency_list;

    // Graph Constructor
    Graph(int vertices) {
        num_vertices = vertices;
        num_edges = 0;
        adjacency_list.resize(vertices);
    }

    // Adds an undirected edge between vertex u and vertex v
    void addEdge(int u, int v) {
        // create edge
        Edge forward_edge;
        forward_edge.neighbor = v;
        forward_edge.edge_id = num_edges;
        // add edge to adjacency list
        adjacency_list[u].push_back(forward_edge);

        // undirected edge involves creating 2 directed edges with the same ID so we do it again
        Edge backward_edge;
        backward_edge.neighbor = u;
        backward_edge.edge_id = num_edges;
        adjacency_list[v].push_back(backward_edge);

        num_edges = num_edges + 1;
    }
};

/* [ VALIDITY CHECK HELPER 1 ] */
// Use DFS to check if all connected vertices can be reached from one another.
bool isConnected(Graph& G) {
    int start_node = -1;

    // Find a starting vertex that has at least one edge
    for (int i = 0; i < G.num_vertices; i++) {
        if (G.adjacency_list[i].size() > 0) {
            start_node = i;
            break;
        }
    }

    // Edge Case: graph with no edges
    if (start_node == -1) {
        return true;
    }

    // Initialize a boolean list, setting all vertices as false
    std::vector<bool> visited(G.num_vertices, false);
    std::vector<int> search_stack;

    search_stack.push_back(start_node);
    visited[start_node] = true;

    // DFS search on the graph, trying to visit every vertex
    while (search_stack.size() > 0) {
        // Grab the next destination from our stack
        int current = search_stack.back();
        search_stack.pop_back();

        // Check all neighbors of the current vertex
        for (int i = 0; i < G.adjacency_list[current].size(); i++) {
            int next_node = G.adjacency_list[current][i].neighbor;
            // If a new destination is found, add it to our stack
            if (visited[next_node] == false) {
                visited[next_node] = true;
                search_stack.push_back(next_node);
            }
        }
    }

    // Verify that every vertex with edges was visited
    for (int i = 0; i < G.num_vertices; i++) {
        if (G.adjacency_list[i].size() > 0 && visited[i] == false) {
            return false;
        }
    }

    return true;
}

/* [ VALIDITY CHECK HELPER 2 ] */
int countOddDegreeVertices(Graph& G) {
    int odd_count = 0;

    for (int i = 0; i < G.num_vertices; i++) {
        int degree = G.adjacency_list[i].size();
        if (degree % 2 != 0) {
            odd_count = odd_count + 1;
        }
    }

    return odd_count;
}

// Returns true if 1) the graph is connected and 2) EVERY vertex has an even degree.
bool isEulerian(Graph& G) {
    if (isConnected(G) == true && countOddDegreeVertices(G) == 0) {
        return true;
    }
    return false;
}
// Returns true if 1) the graph is connected and 2) EXACTLY TWO vertices have an odd degree.
bool isSemiEulerian(Graph& G) {
    if (isConnected(G) == true && countOddDegreeVertices(G) == 2) {
        return true;
    }
    return false;
}

/* [ STARTING VERTEX HELPER FUNCTIONS ]*/
// For an Eulerian circuit, we can start at any vertex that has edges.
int getEulerianStart(Graph& G) {
    for (int i = 0; i < G.num_vertices; i++) {
        if (G.adjacency_list[i].size() > 0) {
            return i;
        }
    }
    return 0;
}
// For a Semi-Eulerian trail, we MUST start at one of the two odd-degree vertices.
int getSemiEulerianStart(Graph& G) {
    for (int i = 0; i < G.num_vertices; i++) {
        if (G.adjacency_list[i].size() % 2 != 0) {
            return i;
        }
    }
    return 0;
}

// Helper function 1
bool hasAvailableEdges(int current_vertex, Graph& G, std::vector<int>& next_edge_index, std::vector<bool>& edge_used) {
    // Retrieve bookmark
    int index = next_edge_index[current_vertex];
    int total_edges_for_vertex = G.adjacency_list[current_vertex].size();

    while (index < total_edges_for_vertex) {
        int id = G.adjacency_list[current_vertex][index].edge_id;
        if (edge_used[id] == true) {
            // Skip over used edges
            index = index + 1;
            next_edge_index[current_vertex] = index;
        } else {
            // Return available unused edge
            return true;
        }
    }

    // all edges exhausted
    return false;
}
// Helper function 2
int takeNextUnusedEdge(int current_vertex, Graph& G, std::vector<int>& next_edge_index, std::vector<bool>& edge_used) {
    int index = next_edge_index[current_vertex];
    Edge chosen_edge = G.adjacency_list[current_vertex][index];

    // Mark edge as used
    edge_used[chosen_edge.edge_id] = true;

    // Advance bookmark
    next_edge_index[current_vertex] = index + 1;

    // "traverse" edge and return the vertex we arrive at
    return chosen_edge.neighbor;
}

/* [[ HIERHOLZER'S ALGORITHM ]] */
std::vector<int> findEulerianTrail(Graph& G) {
    // Quit if Eulerian trail is not possible
    if (isEulerian(G) == false && isSemiEulerian(G) == false) {
        std::cout << "No Eulerian trail exists.\n";
        return {};
    }

    /* [ STARTING VERTEX METHODOLOGY ]*/
    int start_vertex = 0;
    if (isEulerian(G) == true) {
        start_vertex = getEulerianStart(G);
    } else {
        start_vertex = getSemiEulerianStart(G);
    }

    std::vector<int> next_edge_index(G.num_vertices, 0); // Adjacency list bookmark
    std::vector<bool> edge_used(G.num_edges, false); // Tracks which edge IDs have been walked
    std::vector<int> path_stack; // to-be-explored vertices
    std::vector<int> final_trail; // The completed trail (built backwards)

    path_stack.push_back(start_vertex);

    /* [ WALK METHODOLOGY ]*/
    // walk until to-be-explored vertices are exhausted
    while (path_stack.size() > 0) {
        int current_vertex = path_stack.back();

        /* [ CLOSED SUBTOUR DETECTION METHODOLOGY ]*/
        if (hasAvailableEdges(current_vertex, G, next_edge_index, edge_used) == true) {
            // Walk
            int next_vertex = takeNextUnusedEdge(current_vertex, G, next_edge_index, edge_used);
            path_stack.push_back(next_vertex);
        } else {
            /* [ BACKTRACKING METHODOLOGY ] */
            final_trail.push_back(current_vertex);
            path_stack.pop_back();
        }
    }

    // Reverse list to retrieve completed trail
    std::reverse(final_trail.begin(), final_trail.end());

    return final_trail;
}

/* [[ TEST RUNS BELOW ]]*/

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

// Eulerian trail verifier
bool verifyTrail(Graph& G, std::vector<int>& trail) {
    // verifying the expected amount of visited vertices for a Eulerian Trail
    if (trail.size() != (size_t)(G.num_edges + 1)) {
        return false;
    }

    std::vector<bool> edge_checked(G.num_edges, false);

    for (size_t i = 0; i < trail.size() - 1; i++) {
        int u = trail[i];
        int v = trail[i + 1];

        bool found = false;
        // visits all neighbors of u
        for (size_t j = 0; j < G.adjacency_list[u].size(); j++) {
            Edge e = G.adjacency_list[u][j];
            // once the u-v edge is found, check it off
            if (e.neighbor == v && edge_checked[e.edge_id] == false) {
                edge_checked[e.edge_id] = true;
                found = true;
                break;
            }
        }

        // Return false if an edge in our trail path is ever not found or double counted
        if (found == false) {
            return false;
        }
    }

    return true;
}

int main() {
    // consistent seed value for our test runs
    srand(67);

    // Runs 1–10: 1k to 10k vertices (Eulerian)
    // Runs 11–20: 1k to 10k vertices (Semi-Eulerian)
    std::vector<int> vertex_counts = {
        1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000,
        1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000
    };

    // the triangle counts I settled on
    std::vector<int> triangle_counts = {
        800, 1600, 2400, 3200, 4000, 4800, 5600, 6400, 7200, 8000,
        800, 1600, 2400, 3200, 4000, 4800, 5600, 6400, 7200, 8000
    };

    std::vector<bool> semi_eulerian_flags = {
        false, false, false, false, false, false, false, false, false, false,
        true,  true,  true,  true,  true,  true,  true,  true,  true,  true
    };

    // data column header
    std::cout << std::left
              << std::setw(6)  << "Run"
              << std::setw(10) << "Vertices"
              << std::setw(10) << "Edges"
              << std::setw(16) << "Graph Type"
              << std::setw(14) << "Time (ms)"
              << "Valid?\n";
    std::cout << std::string(64, '-') << "\n";

    for (size_t i = 0; i < vertex_counts.size(); i++) {
        int V = vertex_counts[i];
        int T = triangle_counts[i];
        bool is_semi = semi_eulerian_flags[i];

        Graph G = buildTestGraph(V, T, is_semi);

        auto start_time = std::chrono::high_resolution_clock::now();
        std::vector<int> trail = findEulerianTrail(G);
        auto end_time = std::chrono::high_resolution_clock::now();

        std::chrono::duration<double, std::milli> elapsed = end_time - start_time;
        bool passed = verifyTrail(G, trail);

        // test run outputs
        std::cout << std::left
                  << std::setw(6)  << (i + 1)
                  << std::setw(10) << G.num_vertices
                  << std::setw(10) << G.num_edges
                  << std::setw(16) << (is_semi ? "Semi-Eulerian" : "Eulerian")
                  << std::setw(14) << std::fixed << std::setprecision(2) << elapsed.count()
                  << (passed ? "PASS" : "FAIL") << "\n";
    }

    return 0;
}