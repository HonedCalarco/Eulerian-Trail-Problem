// Graph representation and validity checks shared by both algorithms
// (moved out of hierholzer.cpp so Fleury and Hierholzer use the exact same graph)

#pragma once

#include <vector>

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
    // (u == v is allowed: a self-loop shows up twice in u's list, so it adds 2 to u's degree)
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

/* [ VALIDITY CHECKS ] */
bool isConnected(Graph& G);
int countOddDegreeVertices(Graph& G);
bool isEulerian(Graph& G);
bool isSemiEulerian(Graph& G);

/* [ STARTING VERTEX HELPER FUNCTIONS ] */
int getEulerianStart(Graph& G);
int getSemiEulerianStart(Graph& G);
// Returns the vertex the trail must start from, or -1 if no Eulerian trail exists
int getStartVertex(Graph& G);

/* [ TRAIL VERIFIER ] */
bool verifyTrail(Graph& G, std::vector<int>& trail);
