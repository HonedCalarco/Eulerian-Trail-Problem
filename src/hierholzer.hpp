// Hierholzer's algorithm, O(E)

#pragma once

#include <vector>

#include "graph.hpp"

// Returns the Eulerian trail as a list of vertices (num_edges + 1 of them), starting at start_vertex
std::vector<int> findEulerianTrailHierholzer(Graph& G, int start_vertex);
