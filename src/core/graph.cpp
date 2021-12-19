#include "core/graph.hpp"
#include <algorithm>
#include <stdexcept>

namespace cryo {

const std::vector<Edge> Graph::empty_edges_;

Graph::Graph(GraphType type) : type_(type) {}

Graph::Graph(const Graph& other)
    : type_(other.type_), nodes_(other.nodes_), adj_(other.adj_),
      edge_index_(other.edge_index_), next_node_id_(other.next_node_id_),
      next_edge_id_(other.next_edge_id_), edge_count_(other.edge_count_) {}

Graph& Graph::operator=(const Graph& other) {
    if (this != &other) {
        type_ = other.type_;
        nodes_ = other.nodes_;
        adj_ = other.adj_;
        edge_index_ = other.edge_index_;
        next_node_id_ = other.next_node_id_;
        next_edge_id_ = other.next_edge_id_;
        edge_count_ = other.edge_count_;
    }
    return *this;
}

Graph::Graph(Graph&& other) noexcept
    : type_(other.type_), nodes_(std::move(other.nodes_)),
      adj_(std::move(other.adj_)), edge_index_(std::move(other.edge_index_)),
      next_node_id_(other.next_node_id_), next_edge_id_(other.next_edge_id_),
      edge_count_(other.edge_count_) {
    other.edge_count_ = 0;
}

Graph& Graph::operator=(Graph&& other) noexcept {
    if (this != &other) {
        type_ = other.type_;
        nodes_ = std::move(other.nodes_);
        adj_ = std::move(other.adj_);
        edge_index_ = std::move(other.edge_index_);
        next_node_id_ = other.next_node_id_;
        next_edge_id_ = other.next_edge_id_;
        edge_count_ = other.edge_count_;
        other.edge_count_ = 0;
    }
    return *this;
}

NodeId Graph::add_node() {
    NodeId id = next_node_id_++;
    nodes_.emplace(id, NodeData(id));
    adj_[id];
    return id;
}

NodeId Graph::add_node_with_id(NodeId id) {
    if (nodes_.count(id)) {
        throw std::runtime_error("Node already exists: " + std::to_string(id));
    }
    nodes_.emplace(id, NodeData(id));
    adj_[id];
    if (id >= next_node_id_) next_node_id_ = id + 1;
    return id;
}

void Graph::remove_node(NodeId id) {
    if (!nodes_.count(id)) return;

    auto& out = adj_[id];
    for (auto& e : out) {
        edge_index_.erase(e.id);
        edge_count_--;
    }
    adj_.erase(id);

    for (auto& [nid, edges] : adj_) {
        size_t before = edges.size();
        edges.erase(
            std::remove_if(edges.begin(), edges.end(),
                [id, this](const Edge& e) {
                    if (e.dst == id) { edge_index_.erase(e.id); return true; }
                    return false;
                }),
            edges.end());
        edge_count_ -= (before - edges.size());
    }

    nodes_.erase(id);
}

bool Graph::has_node(NodeId id) const {
    return nodes_.count(id) > 0;
}

EdgeId Graph::add_edge(NodeId src, NodeId dst, double weight) {
    if (!nodes_.count(src))
        throw std::runtime_error("Source node does not exist: " + std::to_string(src));
    if (!nodes_.count(dst))
        throw std::runtime_error("Destination node does not exist: " + std::to_string(dst));

    EdgeId eid = next_edge_id_++;
    Edge e(eid, src, dst, weight);
    adj_[src].push_back(e);
    edge_index_[eid] = {src, dst};
    edge_count_++;

    if (!is_directed() && src != dst) {
        EdgeId reid = next_edge_id_++;
        Edge re(reid, dst, src, weight);
        adj_[dst].push_back(re);
        edge_index_[reid] = {dst, src};
        edge_count_++;
    }

    return eid;
}

void Graph::remove_edge(EdgeId eid) {
    auto it = edge_index_.find(eid);
    if (it == edge_index_.end()) return;

    NodeId src = it->second.first;
    auto& edges = adj_[src];
    edges.erase(
        std::remove_if(edges.begin(), edges.end(),
            [eid](const Edge& e) { return e.id == eid; }),
        edges.end());
    edge_index_.erase(it);
    edge_count_--;
}

void Graph::remove_edge_between(NodeId src, NodeId dst) {
    auto adj_it = adj_.find(src);
    if (adj_it == adj_.end()) return;

    auto& edges = adj_it->second;
    edges.erase(
        std::remove_if(edges.begin(), edges.end(),
            [dst, this](const Edge& e) {
                if (e.dst == dst) { edge_index_.erase(e.id); edge_count_--; return true; }
                return false;
            }),
        edges.end());

    if (!is_directed()) {
        auto radj_it = adj_.find(dst);
        if (radj_it == adj_.end()) return;
        auto& redges = radj_it->second;
        redges.erase(
            std::remove_if(redges.begin(), redges.end(),
                [src, this](const Edge& e) {
                    if (e.dst == src) { edge_index_.erase(e.id); edge_count_--; return true; }
                    return false;
                }),
            redges.end());
    }
}

bool Graph::has_edge(NodeId src, NodeId dst) const {
    auto it = adj_.find(src);
    if (it == adj_.end()) return false;
    for (auto& e : it->second) {
        if (e.dst == dst) return true;
    }
    return false;
}

const Edge* Graph::get_edge(NodeId src, NodeId dst) const {
    auto it = adj_.find(src);
    if (it == adj_.end()) return nullptr;
    for (auto& e : it->second) {
        if (e.dst == dst) return &e;
    }
    return nullptr;
}

const std::vector<Edge>& Graph::out_edges(NodeId id) const {
    auto it = adj_.find(id);
    if (it == adj_.end()) return empty_edges_;
    return it->second;
}

std::vector<Edge> Graph::in_edges(NodeId id) const {
    std::vector<Edge> result;
    for (auto& [nid, edges] : adj_) {
        for (auto& e : edges) {
            if (e.dst == id) result.push_back(e);
        }
    }
    return result;
}

std::vector<NodeId> Graph::neighbors(NodeId id) const {
    std::vector<NodeId> result;
    auto it = adj_.find(id);
    if (it == adj_.end()) return result;
    std::unordered_set<NodeId> seen;
    for (auto& e : it->second) {
        if (seen.insert(e.dst).second) result.push_back(e.dst);
    }
    return result;
}

std::vector<NodeId> Graph::predecessors(NodeId id) const {
    std::vector<NodeId> result;
    std::unordered_set<NodeId> seen;
    for (auto& [nid, edges] : adj_) {
        for (auto& e : edges) {
            if (e.dst == id && seen.insert(nid).second) {
                result.push_back(nid);
            }
        }
    }
    return result;
}

size_t Graph::out_degree(NodeId id) const {
    auto it = adj_.find(id);
    if (it == adj_.end()) return 0;
    return it->second.size();
}

size_t Graph::in_degree(NodeId id) const {
    size_t count = 0;
    for (auto& [nid, edges] : adj_) {
        for (auto& e : edges) {
            if (e.dst == id) count++;
        }
    }
    return count;
}

size_t Graph::degree(NodeId id) const {
    if (is_directed()) return out_degree(id) + in_degree(id);
    return out_degree(id);
}

void Graph::set_node_property(NodeId id, const std::string& key, PropertyValue val) {
    auto it = nodes_.find(id);
    if (it == nodes_.end())
        throw std::runtime_error("Node does not exist: " + std::to_string(id));
    it->second.props[key] = std::move(val);
}

const PropertyValue* Graph::get_node_property(NodeId id, const std::string& key) const {
    auto nit = nodes_.find(id);
    if (nit == nodes_.end()) return nullptr;
    auto pit = nit->second.props.find(key);
    if (pit == nit->second.props.end()) return nullptr;
    return &pit->second;
}

void Graph::set_edge_property(EdgeId eid, const std::string& key, PropertyValue val) {
    auto it = edge_index_.find(eid);
    if (it == edge_index_.end())
        throw std::runtime_error("Edge does not exist: " + std::to_string(eid));
    NodeId src = it->second.first;
    for (auto& e : adj_[src]) {
        if (e.id == eid) {
            e.props[key] = std::move(val);
            return;
        }
    }
}

std::vector<NodeId> Graph::node_ids() const {
    std::vector<NodeId> ids;
    ids.reserve(nodes_.size());
    for (auto& [id, _] : nodes_) ids.push_back(id);
    std::sort(ids.begin(), ids.end());
    return ids;
}

std::vector<Edge> Graph::all_edges() const {
    std::vector<Edge> result;
    std::unordered_set<EdgeId> seen;
    for (auto& [nid, edges] : adj_) {
        for (auto& e : edges) {
            if (seen.insert(e.id).second) result.push_back(e);
        }
    }
    return result;
}

Graph Graph::transpose() const {
    Graph g(type_);
    for (auto& [id, data] : nodes_) {
        g.add_node_with_id(id);
        g.nodes_[id].props = data.props;
    }
    for (auto& [nid, edges] : adj_) {
        for (auto& e : edges) {
            g.add_edge(e.dst, e.src, e.weight);
        }
    }
    return g;
}

Graph Graph::subgraph(const std::unordered_set<NodeId>& node_set) const {
    Graph g(type_);
    for (auto nid : node_set) {
        if (nodes_.count(nid)) {
            g.add_node_with_id(nid);
            g.nodes_[nid].props = nodes_.at(nid).props;
        }
    }
    for (auto& [nid, edges] : adj_) {
        if (!node_set.count(nid)) continue;
        for (auto& e : edges) {
            if (node_set.count(e.dst)) {
                if (is_directed() || e.src < e.dst) {
                    g.add_edge(e.src, e.dst, e.weight);
                }
            }
        }
    }
    return g;
}

void Graph::clear() {
    nodes_.clear();
    adj_.clear();
    edge_index_.clear();
    edge_count_ = 0;
}

void Graph::for_each_node(std::function<void(NodeId)> fn) const {
    for (auto& [id, _] : nodes_) fn(id);
}

void Graph::for_each_edge(std::function<void(const Edge&)> fn) const {
    for (auto& [nid, edges] : adj_) {
        for (auto& e : edges) fn(e);
    }
}

double Graph::total_weight() const {
    double total = 0.0;
    for (auto& [nid, edges] : adj_) {
        for (auto& e : edges) total += e.weight;
    }
    if (!is_directed()) total /= 2.0;
    return total;
}

std::vector<NodeId> Graph::leaf_nodes() const {
    std::vector<NodeId> leaves;
    for (auto& [nid, edges] : adj_) {
        if (edges.empty()) leaves.push_back(nid);
    }
    std::sort(leaves.begin(), leaves.end());
    return leaves;
}

std::vector<NodeId> Graph::root_nodes() const {
    std::unordered_set<NodeId> has_incoming;
    for (auto& [nid, edges] : adj_) {
        for (auto& e : edges) has_incoming.insert(e.dst);
    }
    std::vector<NodeId> roots;
    for (auto& [nid, _] : nodes_) {
        if (!has_incoming.count(nid)) roots.push_back(nid);
    }
    std::sort(roots.begin(), roots.end());
    return roots;
}

bool Graph::is_tree() const {
    if (is_directed()) return false;
    if (node_count() == 0) return true;
    size_t unique_edges = 0;
    std::unordered_set<EdgeId> seen;
    for (auto& [nid, edges] : adj_) {
        for (auto& e : edges) {
            if (e.src <= e.dst && seen.insert(e.id).second) unique_edges++;
        }
    }
    return unique_edges == node_count() - 1;
}

size_t Graph::max_degree() const {
    size_t max_d = 0;
    for (auto& [nid, _] : nodes_) max_d = std::max(max_d, degree(nid));
    return max_d;
}

size_t Graph::min_degree() const {
    if (nodes_.empty()) return 0;
    size_t min_d = SIZE_MAX;
    for (auto& [nid, _] : nodes_) min_d = std::min(min_d, degree(nid));
    return min_d;
}

Graph Graph::complement() const {
    Graph g(type_);
    for (auto& [id, data] : nodes_) {
        g.add_node_with_id(id);
    }
    auto ids = node_ids();
    for (size_t i = 0; i < ids.size(); i++) {
        size_t start = is_directed() ? 0 : i + 1;
        for (size_t j = start; j < ids.size(); j++) {
            if (ids[i] != ids[j] && !has_edge(ids[i], ids[j])) {
                g.add_edge(ids[i], ids[j]);
            }
        }
    }
    return g;
}

} // namespace cryo