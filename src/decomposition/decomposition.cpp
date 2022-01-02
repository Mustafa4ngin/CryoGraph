#include "decomposition/decomposition.hpp"
#include <algorithm>
#include <queue>
#include <set>
#include <numeric>

namespace cryo {

Graph KCoreResult::k_core_subgraph(const Graph& g, size_t k) const {
    std::unordered_set<NodeId> keep;
    for (auto& [nid, c] : coreness) {
        if (c >= k) keep.insert(nid);
    }
    return g.subgraph(keep);
}

KCoreResult k_core_decomposition(const Graph& g) {
    KCoreResult res;
    res.max_k = 0;
    auto ids = g.node_ids();
    if (ids.empty()) return res;

    std::unordered_map<NodeId, size_t> deg;
    for (auto nid : ids) deg[nid] = g.out_degree(nid);

    std::unordered_set<NodeId> removed;

    using PQEntry = std::pair<size_t, NodeId>;
    std::priority_queue<PQEntry, std::vector<PQEntry>, std::greater<PQEntry>> pq;
    for (auto nid : ids) pq.push({deg[nid], nid});

    while (!pq.empty()) {
        auto [d, nid] = pq.top();
        pq.pop();
        if (removed.count(nid)) continue;
        if (d != deg[nid]) continue;

        res.coreness[nid] = d;
        res.max_k = std::max(res.max_k, d);
        removed.insert(nid);

        for (auto& e : g.out_edges(nid)) {
            if (!removed.count(e.dst)) {
                if (deg[e.dst] > d) {
                    deg[e.dst]--;
                    pq.push({deg[e.dst], e.dst});
                }
            }
        }
    }
    return res;
}

DegreeSequence degree_sequence(const Graph& g) {
    DegreeSequence ds;
    auto ids = g.node_ids();
    ds.sequence.reserve(ids.size());
    for (auto nid : ids) {
        ds.sequence.push_back(g.out_degree(nid));
    }
    std::sort(ds.sequence.begin(), ds.sequence.end(), std::greater<size_t>());

    ds.max_degree = ds.sequence.empty() ? 0 : ds.sequence.front();
    ds.min_degree = ds.sequence.empty() ? 0 : ds.sequence.back();
    ds.degree_sum = std::accumulate(ds.sequence.begin(), ds.sequence.end(), (size_t)0);
    ds.mean_degree = ids.empty() ? 0.0 : static_cast<double>(ds.degree_sum) / ids.size();
    ds.is_graphical = is_graphical_sequence(ds.sequence);
    return ds;
}

bool is_graphical_sequence(std::vector<size_t> seq) {
    if (seq.empty()) return true;
    size_t sum = 0;
    for (auto d : seq) sum += d;
    if (sum % 2 != 0) return false;

    size_t n = seq.size();
    std::sort(seq.begin(), seq.end(), std::greater<size_t>());

    for (size_t k = 1; k <= n; k++) {
        size_t lhs = 0;
        for (size_t i = 0; i < k; i++) lhs += seq[i];
        size_t rhs = k * (k - 1);
        for (size_t i = k; i < n; i++) rhs += std::min(seq[i], k);
        if (lhs > rhs) return false;
    }
    return true;
}

Graph k_degenerate_ordering(const Graph& g, std::vector<NodeId>& order) {
    auto kc = k_core_decomposition(g);
    order.clear();
    std::vector<std::pair<size_t, NodeId>> items;
    for (auto& [nid, c] : kc.coreness) items.push_back({c, nid});
    std::sort(items.begin(), items.end());
    for (auto& [c, nid] : items) order.push_back(nid);
    return kc.k_core_subgraph(g, 0);
}

size_t degeneracy(const Graph& g) {
    return k_core_decomposition(g).max_k;
}

std::vector<NodeId> k_shell(const Graph& g, size_t k) {
    auto kc = k_core_decomposition(g);
    std::vector<NodeId> result;
    for (auto& [nid, c] : kc.coreness) {
        if (c == k) result.push_back(nid);
    }
    std::sort(result.begin(), result.end());
    return result;
}

} // namespace cryo