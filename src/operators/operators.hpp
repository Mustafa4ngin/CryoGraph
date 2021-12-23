#pragma once
#include "core/graph.hpp"

namespace cryo {

Graph graph_union(const Graph& a, const Graph& b);
Graph graph_intersection(const Graph& a, const Graph& b);
Graph graph_difference(const Graph& a, const Graph& b);
Graph graph_symmetric_difference(const Graph& a, const Graph& b);

Graph line_graph(const Graph& g);
Graph edge_contraction(const Graph& g, NodeId u, NodeId v);

Graph reverse_graph(const Graph& g);

bool is_subgraph(const Graph& sub, const Graph& super);

} // namespace cryo