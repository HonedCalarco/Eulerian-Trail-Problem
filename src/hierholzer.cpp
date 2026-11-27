// Hierholzer Algorithm code
// Ian Binstock - 11/25/2026
// (graph code and validity checks moved to graph.cpp, test runs moved to generator.cpp / main.cpp)

#include "hierholzer.hpp"

#include <vector>
#include <algorithm> // std::reverse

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
// start_vertex comes from getStartVertex(), which also checks that an Eulerian trail exists.
// That check is shared with Fleury, so it is done before the timer starts.
std::vector<int> findEulerianTrailHierholzer(Graph& G, int start_vertex) {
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
