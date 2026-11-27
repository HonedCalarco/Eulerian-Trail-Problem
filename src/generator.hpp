// Graph builders for the experiments and test runs

#pragma once

#include "graph.hpp"

// Random connected Eulerian or semi-Eulerian multigraph with exactly num_edges edges (random walk method from the proposal).
// is_closed is set to true if the walk ended where it started (Eulerian) and false otherwise (semi-Eulerian).
Graph buildRandomEulerianGraph(int num_edges, bool& is_closed, int num_candidates);

// Same, with the default candidate pool from the proposal: ceil(E / 1.4)
Graph buildRandomEulerianGraph(int num_edges, bool& is_closed);

// Ian's test graphs: a ring plus extra triangles, optionally with one extra edge to make it semi-Eulerian
Graph buildTestGraph(int num_vertices, int extra_triangles, bool make_semi_eulerian);
