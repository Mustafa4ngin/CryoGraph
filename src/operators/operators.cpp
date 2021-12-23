#include "operators/operators.hpp"
#include <algorithm>
#include <unordered_set>

namespace cryo {

Graph graph_union(const Graph& a, const Graph& b) {
    Graph g(a.type());
    for (auto nid : a.node_ids()) g.add_node_with_id(nid);
    for (auto nid : b.node_ids()) {
        if (!g.has_node(nid)) g.add_node_with_id(nid);
    }
    std::set<std::pair<NodeId, NodeId>> added;
    auto add_edges = [&](const Graph& src) {
        src.for_each_edge([&](const Edge& e) {
            if (!src.is_directed() && e.src > e.dst) return;
            if (added.insert({e.src, e.dst}).second) {
                g.add_edge(e.src, e.dst, e.weight);
            }
        });
    };
    add_edges(a);
    add_edges(b);
    return g;
}

Graph graph_intersection(const Graph& a, const Graph& b) {
    Graph g(a.type());
    for (auto nid : a.node_ids()) {
        if (b.has_node(nid)) g.add_node_with_id(nid);
    }
    std::set<std::pair<NodeId, NodeId>> added;
    a.for_each_edge([&](const Edge& e) {
        if (!a.is_directed() && e.src > e.dst) return;
        if (b.has_edge(e.src, e.dst) && g.has_node(e.src) && g.has_node(e.dst)) {
            if (added.insert({e.src, e.dst}).second) {
                g.add_edge(e.src, e.dst, e.weight);
            }
        }
    });
    return g;
}

Graph graph_difference(const Graph& a, const Graph& b) {
    Graph g(a.type());
    for (auto nid : a.node_ids()) g.add_node_with_id(nid);
    a.for_each_edge([&](const Edge& e) {
        if (!a.is_directed() && e.src > e.dst) return;
        if (!b.has_edge(e.src, e.dst)) {
            g.add_edge(e.src, e.dst, e.weight);
        }
    });
    return g;
}

Graph graph_symmetric_difference(const Graph& a, const Graph& b) {
    Graph g(a.type());
    for (auto nid : a.node_ids()) {
        if (!g.has_node(nid)) g.add_node_with_id(nid);
    }
    for (auto nid : b.node_ids()) {
        if (!g.has_node(nid)) g.add_node_with_id(nid);
    }
    std::set<std::pair<NodeId, NodeId>> added;
    a.for_each_edge([&](const Edge& e) {
        if (!a.is_directed() && e.src > e.dst) return;
        if (!b.has_edge(e.src, e.dst) && added.insert({e.src, e.dst}).second) {
            g.add_edge(e.src, e.dst, e.weight);
        }
    });
    b.for_each_edge([&](const Edge& e) {
        if (!b.is_directed() && e.src > e.dst) return;
        if (!a.has_edge(e.src, e.dst) && added.insert({e.src, e.dst}).second) {
            g.add_edge(e.src, e.dst, e.weight);
        }
    });
    return g;
}

Graph line_graph(const Graph& g) {
    Graph lg(g.type());
    std::vector<Edge> edges;
    std::unordered_set<EdgeId> seen;
    g.for_each_edge([&](const Edge& e) {
        if (!g.is_directed() && e.src > e.dst) return;
        if (seen.insert(e.id).second) edges.push_back(e);
    });

    for (size_t i = 0; i < edges.size(); i++) {
        lg.add_node_with_id(i);
    }

    for (size_t i = 0; i < edges.size(); i++) {
        for (size_t j = i + 1; j < edges.size(); j++) {
            bool share = (edges[i].src == edges[j].src ||
                         edges[i].src == edges[j].dst ||
                         edges[i].dst == edges[j].src ||
                         edges[i].dst == edges[j].dst);
            if (share) {
                if (g.is_directed()) {
                    if (edges[i].dst == edges[j].src) lg.add_edge(i, j);
                    if (edges[j].dst == edges[i].src) lg.add_edge(j, i);
                } else {
                    lg.add_edge(i, j);
                }
            }
        }
    }
    return lg;
}

Graph edge_contraction(const Graph& g, NodeId u, NodeId v) {
    if (!g.has_edge(u, v) && !g.has_edge(v, u)) return g;

    Graph result(g.type());
    for (auto nid : g.node_ids()) {
        if (nid != v) result.add_node_with_id(nid);
    }

    std::set<std::pair<NodeId, NodeId>> added;
    g.for_each_edge([&](const Edge& e) {
        if (!g.is_directed() && e.src > e.dst) return;
        NodeId s = (e.src == v) ? u : e.src;
        NodeId d = (e.dst == v) ? u : e.dst;
        if (s == d) return;
        if (added.insert({std::min(s, d), std::max(s, d)}).second) {
            result.add_edge(s, d, e.weight);
        }
    });
    return result;
}

Graph reverse_graph(const Graph& g) {
    return g.transpose();
}

bool is_subgraph(const Graph& sub, const Graph& super) {
    for (auto nid : sub.node_ids()) {
        if (!super.has_node(nid)) return false;
    }
    bool all_edges = true;
    sub.for_each_edge([&](const Edge& e) {
        if (!sub.is_directed() && e.src > e.dst) return;
        if (!super.has_edge(e.src, e.dst)) all_edges = false;
    });
    return all_edges;
}

} // namespace cryo