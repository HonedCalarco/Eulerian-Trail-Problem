// Fleury Algorithm code
// Connor Calarco - 11/25/2026

#include "fleury.hpp"

#include <vector>
#include <algorithm>

using namespace std;

/* [ REMAINING GRAPH ] */
// Fleury deletes every edge it walks over, so it works on its own copy of the adjacency list.
// Each undirected edge is stored twice (once at each end, or twice in the same list for a self-loop),
// so each copy gets a "slot": edge e's two copies are slots 2e and 2e + 1.
// Knowing where each slot sits lets us delete an edge in O(1) instead of searching for it.
struct RemainingEdge {
    int neighbor;
    int edge_id;
    int slot;
};

struct RemainingGraph {
    vector<vector<RemainingEdge>> adjacency_list;
    vector<int> slot_vertex; // which vertex's list each slot is in
    vector<int> slot_position; // where in that list each slot is

    RemainingGraph(Graph& G) {
        adjacency_list.resize(G.num_vertices);
        slot_vertex.resize(2 * G.num_edges);
        slot_position.resize(2 * G.num_edges);
        vector<bool> seen_once(G.num_edges, false);

        for (int v = 0; v < G.num_vertices; v++) {
            adjacency_list[v].reserve(G.adjacency_list[v].size());
            for (const Edge& e : G.adjacency_list[v]) {
                // first copy of an edge we find gets slot 2e, the second gets 2e + 1
                int slot = 2 * e.edge_id + (seen_once[e.edge_id] ? 1 : 0);
                seen_once[e.edge_id] = true;

                slot_vertex[slot] = v;
                slot_position[slot] = adjacency_list[v].size();
                adjacency_list[v].push_back({e.neighbor, e.edge_id, slot});
            }
        }
    }

    // Delete one copy of an edge by moving the last entry of the list into its place
    void removeSlot(int slot) {
        int v = slot_vertex[slot];
        int position = slot_position[slot];

        RemainingEdge last = adjacency_list[v].back();
        adjacency_list[v][position] = last;
        slot_position[last.slot] = position;
        adjacency_list[v].pop_back();
    }

    // Delete both copies of an edge
    void removeEdge(int edge_id) {
        removeSlot(2 * edge_id);
        removeSlot(2 * edge_id + 1);
    }
};

/* [ BRIDGE TEST ] */
// Can we still get from source to target in the remaining graph without using edge skip_edge_id?
// If not, that edge is a bridge. Iterative DFS, worst case O(V + E), but it stops as soon as it reaches target.
// visited_mark[x] == search_number means x was visited during this search. Using a new number each search
// means we don't have to reset an O(V) visited list every time, which would cancel out the early stop.
bool canReachWithoutEdge(RemainingGraph& R, int source, int target, int skip_edge_id,
                         vector<int>& visited_mark, int& search_number, vector<int>& search_stack) {
    search_number = search_number + 1;
    search_stack.clear();

    search_stack.push_back(source);
    visited_mark[source] = search_number;

    while (!search_stack.empty()) {
        int current = search_stack.back();
        search_stack.pop_back();

        // Check all remaining neighbors of the current vertex
        for (const RemainingEdge& e : R.adjacency_list[current]) {
            // pretend the edge we are testing is already gone,
            // and don't revisit vertices this search has already reached
            if (e.edge_id == skip_edge_id || visited_mark[e.neighbor] == search_number) {
                continue;
            }

            // reached the other end another way, so the edge is not a bridge
            if (e.neighbor == target) {
                return true;
            }

            visited_mark[e.neighbor] = search_number;
            search_stack.push_back(e.neighbor);
        }
    }

    // target was never reached, so the edge is a bridge
    return false;
}

/* [[ FLEURY'S ALGORITHM ]] */
// start_vertex comes from getStartVertex(), which also checks that an Eulerian trail exists.
// That check is shared with Hierholzer, so it is done before the timer starts.
vector<int> findEulerianTrailFleury(Graph& G, int start_vertex) {
    RemainingGraph R(G);

    // reused by every bridge test
    vector<int> visited_mark(G.num_vertices, 0);
    int search_number = 0;
    vector<int> search_stack;

    vector<int> trail;
    int current_vertex = start_vertex;
    trail.push_back(current_vertex);

    /* [ WALK METHODOLOGY ] */
    // every step crosses and deletes one edge
    for (int step = 0; step < G.num_edges; step++) {
        vector<RemainingEdge>& edges = R.adjacency_list[current_vertex];

        // Stuck with edges left over, only possible if the graph had no Eulerian trail from here.
        // The trail comes back too short and verifyTrail() reports it.
        if (edges.empty()) {
            break;
        }

        /* [ EDGE CHOICE METHODOLOGY ] */
        // If there is only one edge left we have to take it, bridge or not.
        // Otherwise take the first edge that is not a bridge. If a vertex has 2+ edges left at least one of them
        // is not a bridge, so the search always finds one for a valid graph.
        // A self-loop is never a bridge, so it skips the reachability search.
        auto chosen = edges.begin();
        if (edges.size() > 1) {
            auto found = find_if(edges.begin(), edges.end(), [&](const RemainingEdge& e) {
                    return e.neighbor == current_vertex || canReachWithoutEdge(R, current_vertex, e.neighbor, 
                            e.edge_id, visited_mark, search_number, search_stack);
                    });
            if (found != edges.end()) {
                chosen = found;
            }
        }

        /* [ TRAVERSE AND DELETE METHODOLOGY ] */
        // copy the edge out before removeEdge() reshuffles the list under the iterator
        RemainingEdge chosen_edge = *chosen;
        R.removeEdge(chosen_edge.edge_id);
        current_vertex = chosen_edge.neighbor;
        trail.push_back(current_vertex);
    }

    return trail;
}
