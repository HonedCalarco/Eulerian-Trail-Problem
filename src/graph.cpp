// Validity checks, starting vertex helpers and the trail verifier shared by both algorithms
// (moved out of hierholzer.cpp so Fleury and Hierholzer use the exact same code)

#include "graph.hpp"

#include <vector>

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
        for (size_t i = 0; i < G.adjacency_list[current].size(); i++) {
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

// Picks the starting vertex for either algorithm, or returns -1 if no Eulerian trail is possible.
// Both algorithms need this, so it is done before the timer starts and only the algorithms themselves get timed.
int getStartVertex(Graph& G) {
    if (isEulerian(G) == true) {
        return getEulerianStart(G);
    }
    if (isSemiEulerian(G) == true) {
        return getSemiEulerianStart(G);
    }
    return -1;
}

/* [ TRAIL VERIFIER ] */
// Eulerian trail verifier: every edge is used exactly once and consecutive vertices share an edge.
// Parallel edges between the same two vertices are interchangeable, so taking the first unchecked one is fine.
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
