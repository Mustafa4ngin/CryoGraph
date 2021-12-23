#include "test_framework.hpp"
#include "operators/operators.hpp"
using namespace cryo;
using namespace cryo_test;

CRYO_TEST(GraphOps, Union) {
    Graph a(GraphType::Undirected), b(GraphType::Undirected);
    a.add_node_with_id(0); a.add_node_with_id(1); a.add_edge(0, 1);
    b.add_node_with_id(1); b.add_node_with_id(2); b.add_edge(1, 2);
    auto u = graph_union(a, b);
    assert_eq(u.node_count(), (size_t)3);
    assert_true(u.has_edge(0, 1));
    assert_true(u.has_edge(1, 2));
}

CRYO_TEST(GraphOps, Intersection) {
    Graph a(GraphType::Undirected), b(GraphType::Undirected);
    a.add_node_with_id(0); a.add_node_with_id(1); a.add_node_with_id(2);
    b.add_node_with_id(1); b.add_node_with_id(2); b.add_node_with_id(3);
    a.add_edge(0, 1); a.add_edge(1, 2);
    b.add_edge(1, 2); b.add_edge(2, 3);
    auto inter = graph_intersection(a, b);
    assert_eq(inter.node_count(), (size_t)2);
    assert_true(inter.has_edge(1, 2));
}

CRYO_TEST(GraphOps, Difference) {
    Graph a(GraphType::Undirected), b(GraphType::Undirected);
    a.add_node_with_id(0); a.add_node_with_id(1); a.add_node_with_id(2);
    b.add_node_with_id(0); b.add_node_with_id(1); b.add_node_with_id(2);
    a.add_edge(0, 1); a.add_edge(1, 2);
    b.add_edge(1, 2);
    auto d = graph_difference(a, b);
    assert_true(d.has_edge(0, 1));
    assert_false(d.has_edge(1, 2));
}

CRYO_TEST(GraphOps, SymDiff) {
    Graph a(GraphType::Undirected), b(GraphType::Undirected);
    a.add_node_with_id(0); a.add_node_with_id(1); a.add_node_with_id(2);
    b.add_node_with_id(0); b.add_node_with_id(1); b.add_node_with_id(2);
    a.add_edge(0, 1); a.add_edge(1, 2);
    b.add_edge(1, 2); b.add_edge(0, 2);
    auto sd = graph_symmetric_difference(a, b);
    assert_true(sd.has_edge(0, 1));
    assert_true(sd.has_edge(0, 2));
    assert_false(sd.has_edge(1, 2));
}

CRYO_TEST(GraphOps, LineGraph) {
    Graph g(GraphType::Undirected);
    for (int i = 0; i < 4; i++) g.add_node_with_id(i);
    g.add_edge(0, 1); g.add_edge(1, 2); g.add_edge(2, 3);
    auto lg = line_graph(g);
    assert_eq(lg.node_count(), (size_t)3);
    assert_true(lg.has_edge(0, 1));
    assert_true(lg.has_edge(1, 2));
}

CRYO_TEST(GraphOps, EdgeContraction) {
    Graph g(GraphType::Undirected);
    for (int i = 0; i < 4; i++) g.add_node_with_id(i);
    g.add_edge(0, 1); g.add_edge(1, 2); g.add_edge(2, 3);
    auto c = edge_contraction(g, 1, 2);
    assert_false(c.has_node(2));
    assert_true(c.has_node(1));
    assert_true(c.has_edge(0, 1));
    assert_true(c.has_edge(1, 3));
}

CRYO_TEST(GraphOps, IsSubgraph) {
    Graph a(GraphType::Undirected), b(GraphType::Undirected);
    a.add_node_with_id(0); a.add_node_with_id(1); a.add_edge(0, 1);
    b.add_node_with_id(0); b.add_node_with_id(1); b.add_node_with_id(2);
    b.add_edge(0, 1); b.add_edge(1, 2);
    assert_true(is_subgraph(a, b));
    assert_false(is_subgraph(b, a));
}

CRYO_TEST(GraphOps, ReverseGraph) {
    Graph g(GraphType::Directed);
    g.add_node_with_id(0); g.add_node_with_id(1);
    g.add_edge(0, 1);
    auto r = reverse_graph(g);
    assert_false(r.has_edge(0, 1));
    assert_true(r.has_edge(1, 0));
}