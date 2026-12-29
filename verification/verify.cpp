#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

static inline uint64_t pack_arc(int u, int v) {
    return (static_cast<uint64_t>(static_cast<uint32_t>(u)) << 32) |
           static_cast<uint32_t>(v);
}

struct GraphData {
    int n = 0;
    long long m = 0;
    int p = 0;
    std::vector<std::pair<int, int>> raw_edges;
    std::vector<std::vector<int>> perms;
    bool has_trailing = false;
    bool parse_ok = false;
    std::string parse_err;
};

struct VerifyReport {
    int n = 0;
    long long m = 0;
    int p = 0;
    bool is_simple = false;
    long long out_of_range = 0;
    long long self_loops = 0;
    long long dup_edges = 0;
    bool has_trailing = false;
    int min_deg = 0;
    int max_deg = 0;
    bool is_connected = false;
    int components = 0;
    bool is_bipartite = false;
    int part0 = 0;
    int part1 = 0;
    long long odd_edges = 0;
    int radius = 0;
    int diameter = 0;
    int girth = -1;
    long long ordered_pairs_reached = 0;
    std::vector<long long> dist_hist;
    bool perms_valid = false;
    int vertex_orbit_size = 0;
    long long arc_orbit_size = 0;
    bool arc_transitive = false;
    double elapsed_ms = 0.0;
    std::vector<uint64_t> sorted_undirected_edges;
};

static GraphData load_graph(const fs::path& path) {
    GraphData g;
    std::ifstream in(path);
    if (!in) {
        g.parse_err = "cannot open file " + path.string();
        return g;
    }
    long long n_ll = -1, m_ll = -1, p_ll = -1;
    if (!(in >> n_ll >> m_ll >> p_ll) || n_ll <= 0 || m_ll < 0 || p_ll < 0) {
        g.parse_err = "invalid header";
        return g;
    }
    g.n = static_cast<int>(n_ll);
    g.m = m_ll;
    g.p = static_cast<int>(p_ll);
    g.raw_edges.reserve(static_cast<size_t>(g.m));
    for (long long i = 0; i < g.m; ++i) {
        int u = 0, v = 0;
        if (!(in >> u >> v)) {
            g.parse_err = "truncated edge list at edge " + std::to_string(i);
            return g;
        }
        g.raw_edges.emplace_back(u, v);
    }
    g.perms.assign(g.p, std::vector<int>(g.n));
    for (int k = 0; k < g.p; ++k) {
        for (int i = 0; i < g.n; ++i) {
            if (!(in >> g.perms[k][i])) {
                g.parse_err = "truncated permutation " + std::to_string(k) +
                              " at index " + std::to_string(i);
                return g;
            }
        }
    }
    std::string extra;
    g.has_trailing = static_cast<bool>(in >> extra);
    g.parse_ok = true;
    return g;
}

static VerifyReport analyze_graph(const GraphData& g) {
    auto t0 = std::chrono::steady_clock::now();

    VerifyReport r;
    r.n = g.n;
    r.m = static_cast<long long>(g.raw_edges.size());
    r.p = static_cast<int>(g.perms.size());
    r.has_trailing = g.has_trailing;

    std::vector<std::vector<int>> adj(r.n);
    std::vector<uint64_t> undirected_edges;
    undirected_edges.reserve(g.raw_edges.size());

    for (const auto& [u, v] : g.raw_edges) {
        if (u < 0 || u >= r.n || v < 0 || v >= r.n) {
            ++r.out_of_range;
            continue;
        }
        if (u == v) {
            ++r.self_loops;
            continue;
        }
        int a = std::min(u, v);
        int b = std::max(u, v);
        undirected_edges.push_back(pack_arc(a, b));
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    std::sort(undirected_edges.begin(), undirected_edges.end());
    for (size_t i = 1; i < undirected_edges.size(); ++i) {
        if (undirected_edges[i] == undirected_edges[i - 1]) {
            ++r.dup_edges;
        }
    }
    r.sorted_undirected_edges = undirected_edges;

    r.min_deg = std::numeric_limits<int>::max();
    r.max_deg = -1;
    for (int i = 0; i < r.n; ++i) {
        int d = static_cast<int>(adj[i].size());
        r.min_deg = std::min(r.min_deg, d);
        r.max_deg = std::max(r.max_deg, d);
        std::sort(adj[i].begin(), adj[i].end());
    }
    r.is_simple = (r.out_of_range == 0 && r.self_loops == 0 &&
                   r.dup_edges == 0 && !r.has_trailing);

    // Bipartiteness check via BFS 2-coloring across all components
    std::vector<int8_t> color(r.n, -1);
    long long odd_half_edges = 0;
    std::vector<int> q(r.n);
    for (int s = 0; s < r.n; ++s) {
        if (color[s] != -1) continue;
        ++r.components;
        int head = 0, tail = 0;
        color[s] = 0;
        ++r.part0;
        q[tail++] = s;
        while (head < tail) {
            int u = q[head++];
            for (int v : adj[u]) {
                if (color[v] == -1) {
                    color[v] = static_cast<int8_t>(1 - color[u]);
                    if (color[v] == 0) ++r.part0; else ++r.part1;
                    q[tail++] = v;
                } else if (color[v] == color[u]) {
                    ++odd_half_edges;
                }
            }
        }
    }
    r.odd_edges = odd_half_edges / 2;
    r.is_bipartite = (odd_half_edges == 0);
    r.is_connected = (r.components == 1);

    // Exhaustive all-pairs BFS for exact diameter, radius, histogram, and girth
    std::vector<int> dist(r.n);
    std::vector<int> parent(r.n);
    int best_radius = std::numeric_limits<int>::max();
    int best_girth = std::numeric_limits<int>::max();

    for (int s = 0; s < r.n; ++s) {
        std::fill(dist.begin(), dist.end(), -1);
        std::fill(parent.begin(), parent.end(), -1);
        int head = 0, tail = 0;
        dist[s] = 0;
        q[tail++] = s;
        int max_d = 0;
        while (head < tail) {
            int u = q[head++];
            int du = dist[u];
            if (du > max_d) max_d = du;
            for (int v : adj[u]) {
                if (dist[v] == -1) {
                    dist[v] = du + 1;
                    parent[v] = u;
                    q[tail++] = v;
                } else if (parent[u] != v) {
                    int cyc = du + dist[v] + 1;
                    if (cyc < best_girth) best_girth = cyc;
                }
            }
        }
        r.ordered_pairs_reached += tail;
        if (tail < r.n) {
            r.is_connected = false;
        }
        if (max_d > r.diameter) r.diameter = max_d;
        if (max_d < best_radius) best_radius = max_d;
        if (static_cast<int>(r.dist_hist.size()) <= max_d) {
            r.dist_hist.resize(static_cast<size_t>(max_d + 1), 0);
        }
        for (int v = 0; v < r.n; ++v) {
            if (dist[v] >= 0) {
                ++r.dist_hist[static_cast<size_t>(dist[v])];
            }
        }
    }
    r.radius = best_radius;
    r.girth = (best_girth == std::numeric_limits<int>::max()) ? -1 : best_girth;

    // Automorphism and single-arc-orbit verification when permutations are present
    if (r.p > 0) {
        r.perms_valid = true;
        for (int k = 0; k < r.p; ++k) {
            std::vector<uint8_t> seen(r.n, 0);
            for (int i = 0; i < r.n; ++i) {
                int img = g.perms[k][i];
                if (img < 0 || img >= r.n || seen[img]) {
                    r.perms_valid = false;
                    break;
                }
                seen[img] = 1;
            }
            if (!r.perms_valid) break;
            for (uint64_t e : undirected_edges) {
                int u = static_cast<int>(e >> 32);
                int v = static_cast<int>(e & 0xFFFFFFFFULL);
                int pu = g.perms[k][u];
                int pv = g.perms[k][v];
                int a = std::min(pu, pv);
                int b = std::max(pu, pv);
                if (!std::binary_search(undirected_edges.begin(),
                                        undirected_edges.end(),
                                        pack_arc(a, b))) {
                    r.perms_valid = false;
                    break;
                }
            }
            if (!r.perms_valid) break;
        }

        if (r.perms_valid && r.m > 0) {
            std::vector<uint8_t> vvis(r.n, 0);
            int head = 0, tail = 0;
            vvis[0] = 1;
            q[tail++] = 0;
            while (head < tail) {
                int u = q[head++];
                for (int k = 0; k < r.p; ++k) {
                    int nu = g.perms[k][u];
                    if (!vvis[nu]) {
                        vvis[nu] = 1;
                        q[tail++] = nu;
                    }
                }
            }
            r.vertex_orbit_size = tail;

            int start_u = -1, start_v = -1;
            for (int i = 0; i < r.n; ++i) {
                if (!adj[i].empty()) {
                    start_u = i;
                    start_v = adj[i][0];
                    break;
                }
            }
            if (start_u != -1) {
                std::unordered_set<uint64_t> avis;
                avis.reserve(static_cast<size_t>(4 * r.m));
                std::vector<uint64_t> aq;
                aq.reserve(static_cast<size_t>(2 * r.m));
                uint64_t init = pack_arc(start_u, start_v);
                avis.insert(init);
                aq.push_back(init);
                for (size_t idx = 0; idx < aq.size(); ++idx) {
                    int u = static_cast<int>(aq[idx] >> 32);
                    int v = static_cast<int>(aq[idx] & 0xFFFFFFFFULL);
                    for (int k = 0; k < r.p; ++k) {
                        uint64_t nxt = pack_arc(g.perms[k][u], g.perms[k][v]);
                        if (avis.insert(nxt).second) {
                            aq.push_back(nxt);
                        }
                    }
                }
                r.arc_orbit_size = static_cast<long long>(aq.size());
            }
            r.arc_transitive = (r.perms_valid && r.arc_orbit_size == 2 * r.m);
        }
    }

    auto t1 = std::chrono::steady_clock::now();
    r.elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    return r;
}

static void print_report(const std::string& label, const VerifyReport& r) {
    std::cout << "file=" << label
              << " n=" << r.n
              << " m=" << r.m
              << " simple=" << r.is_simple
              << " (oob=" << r.out_of_range
              << ",loops=" << r.self_loops
              << ",dups=" << r.dup_edges
              << ",trailing=" << r.has_trailing << ")"
              << " deg=[" << r.min_deg << "," << r.max_deg << "]"
              << " connected=" << r.is_connected
              << " components=" << r.components
              << " bipartite=" << r.is_bipartite
              << " parts=(" << r.part0 << "," << r.part1 << ")"
              << " odd_edges=" << r.odd_edges
              << " radius=" << r.radius
              << " diameter=" << r.diameter
              << " girth=" << r.girth
              << " ordered_pairs_reached=" << r.ordered_pairs_reached
              << "/" << (static_cast<long long>(r.n) * r.n);
    if (r.p > 0) {
        std::cout << " perms=" << r.p
                  << " perms_valid=" << r.perms_valid
                  << " v_orbit=" << r.vertex_orbit_size << "/" << r.n
                  << " arc_orbit=" << r.arc_orbit_size << "/" << (2 * r.m)
                  << " arc_transitive=" << r.arc_transitive;
    }
    std::cout << " dist_hist=[";
    for (size_t i = 0; i < r.dist_hist.size(); ++i) {
        if (i) std::cout << ",";
        std::cout << r.dist_hist[i];
    }
    std::cout << "] ms=" << r.elapsed_ms << "\n";
}

struct GroupElem {
    int a;
    int b;
    int t;
};

static GroupElem group_mul(GroupElem g, GroupElem h) {
    int u = 0, v = 0;
    switch (g.t % 4) {
        case 0: u = h.a; v = h.b; break;
        case 1: u = -h.b; v = h.a; break;
        case 2: u = -h.a; v = -h.b; break;
        case 3: u = h.b; v = -h.a; break;
    }
    int na = (g.a + u) % 3;
    if (na < 0) na += 3;
    int nb = (g.b + v) % 3;
    if (nb < 0) nb += 3;
    int nt = (g.t + h.t) % 8;
    return {na, nb, nt};
}

static int node_id(GroupElem g, int x) {
    return 16 * (9 * g.t + 3 * g.b + g.a) + x;
}

static bool verify_dep72_reconstruction(const fs::path& dep_path,
                                        const std::vector<uint64_t>& expected_edges) {
    std::ifstream in(dep_path);
    if (!in) {
        std::cerr << "FAIL: cannot open " << dep_path << "\n";
        return false;
    }
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) lines.push_back(line);
    }
    if (lines.size() != 7 || lines[0] != "72,3,8,0,2,1,0,9,19,29") {
        std::cerr << "FAIL: unexpected dep_72.txt format or header\n";
        return false;
    }

    auto parse_ints = [](const std::string& s) {
        std::vector<int> out;
        std::istringstream iss(s);
        int x = 0;
        while (iss >> x) out.push_back(x);
        return out;
    };

    std::vector<int> L = parse_ints(lines[1]);
    std::vector<int> R = parse_ints(lines[2]);
    if (L.size() != 4 || R.size() != 4) {
        std::cerr << "FAIL: invalid direction lists in dep_72.txt\n";
        return false;
    }

    std::array<std::vector<int>, 4> T;
    for (int i = 0; i < 4; ++i) {
        T[i] = parse_ints(lines[static_cast<size_t>(3 + i)]);
        if (T[i].size() != 16) {
            std::cerr << "FAIL: map T_" << i << " does not have 16 entries\n";
            return false;
        }
        std::array<uint8_t, 16> seen{};
        for (int x = 0; x < 16; ++x) {
            int y = T[i][static_cast<size_t>(x)];
            if (y < 0 || y >= 16 || seen[static_cast<size_t>(y)]) {
                std::cerr << "FAIL: map T_" << i << " is not a bijection\n";
                return false;
            }
            seen[static_cast<size_t>(y)] = 1;
        }
        if (R[static_cast<size_t>(i)] <= 0 ||
            T[i][static_cast<size_t>(L[static_cast<size_t>(i)])] !=
                R[static_cast<size_t>(i)]) {
            std::cerr << "FAIL: direction condition T_" << i << "(L_i) == R_i failed\n";
            return false;
        }
        for (int x = 0; x < 16; ++x) {
            for (int y = 0; y < 16; ++y) {
                if (T[i][static_cast<size_t>(x ^ y)] !=
                    (T[i][static_cast<size_t>(x)] ^ T[i][static_cast<size_t>(y)])) {
                    std::cerr << "FAIL: map T_" << i << " is not F_2-linear\n";
                    return false;
                }
            }
        }
    }

    // Right multipliers S corresponding to triple indices 0, 9, 19, 29
    const std::array<GroupElem, 4> S = {
        GroupElem{0, 0, 0},
        GroupElem{0, 0, 1},
        GroupElem{1, 0, 2},
        GroupElem{2, 0, 3}
    };

    std::vector<uint64_t> recon;
    recon.reserve(9216);
    for (int t = 0; t < 8; ++t) {
        for (int b = 0; b < 3; ++b) {
            for (int a = 0; a < 3; ++a) {
                GroupElem g{a, b, t};
                for (int i = 0; i < 4; ++i) {
                    GroupElem gs = group_mul(g, S[static_cast<size_t>(i)]);
                    int rdir = R[static_cast<size_t>(i)];
                    for (int x = 0; x < 16; ++x) {
                        int u = node_id(g, x);
                        int y0 = T[static_cast<size_t>(i)][static_cast<size_t>(x)];
                        int y1 = y0 ^ rdir;
                        int v0 = 1152 + node_id(gs, y0);
                        int v1 = 1152 + node_id(gs, y1);
                        recon.push_back(pack_arc(std::min(u, v0), std::max(u, v0)));
                        recon.push_back(pack_arc(std::min(u, v1), std::max(u, v1)));
                    }
                }
            }
        }
    }
    std::sort(recon.begin(), recon.end());
    recon.erase(std::unique(recon.begin(), recon.end()), recon.end());

    if (recon.size() != 9216 || recon != expected_edges) {
        std::cerr << "FAIL: dep_72.txt reconstruction does not match binary_72.graph edge-for-edge\n";
        return false;
    }

    std::cout << "PASS: dep_72.txt algebraic reconstruction matches binary_72.graph "
              << "edge-for-edge (9216/9216 undirected edges, 4 invertible F_2-linear maps)\n";
    return true;
}

static bool passes_bipartite_8_5_claim(const VerifyReport& r) {
    const std::vector<long long> expected_hist = {
        2304, 18432, 119808, 718848, 2532096, 1916928
    };
    return r.n == 2304 && r.m == 9216 && r.is_simple &&
           r.min_deg == 8 && r.max_deg == 8 &&
           r.is_connected && r.components == 1 &&
           r.is_bipartite && r.part0 == 1152 && r.part1 == 1152 && r.odd_edges == 0 &&
           r.diameter == 5 && r.girth == 4 &&
           r.ordered_pairs_reached == 5308416LL &&
           r.dist_hist == expected_hist;
}

static bool passes_arc_claim(const VerifyReport& r,
                             int exp_n, long long exp_m, int exp_deg,
                             int exp_diam, int exp_girth) {
    return r.n == exp_n && r.m == exp_m && r.is_simple &&
           r.min_deg == exp_deg && r.max_deg == exp_deg &&
           r.is_connected && r.diameter == exp_diam && r.girth == exp_girth &&
           r.ordered_pairs_reached == static_cast<long long>(exp_n) * exp_n &&
           r.perms_valid && r.vertex_orbit_size == exp_n &&
           r.arc_orbit_size == 2 * exp_m && r.arc_transitive;
}

static int run_suite(const fs::path& wdir) {
    bool all_ok = true;

    std::cout << "=== 1. Flagship Bipartite (Delta=8, D=5) Witness ===\n";
    fs::path bin_path = wdir / "binary_72.graph";
    GraphData bin_g = load_graph(bin_path);
    if (!bin_g.parse_ok) {
        std::cerr << "FAIL: " << bin_g.parse_err << "\n";
        return 1;
    }
    VerifyReport bin_r = analyze_graph(bin_g);
    print_report(bin_path.string(), bin_r);
    if (!passes_bipartite_8_5_claim(bin_r)) {
        std::cerr << "FAIL: binary_72.graph failed flagship bipartite (8,5) checks\n";
        all_ok = false;
    } else {
        std::cout << "PASS: binary_72.graph verified (n=2304, m=9216, 8-regular, bipartite (1152,1152), D=5, girth=4)\n";
    }

    std::cout << "\n=== 2. Algebraic Reconstruction from dep_72.txt ===\n";
    if (!verify_dep72_reconstruction(wdir / "dep_72.txt", bin_r.sorted_undirected_edges)) {
        all_ok = false;
    }

    std::cout << "\n=== 3. Six Verified Arc-Transitive Coset Graphs ===\n";
    struct ArcSpec {
        const char* name;
        int n;
        long long m;
        int deg;
        int diam;
        int girth;
    };
    const std::array<ArcSpec, 6> arcs = {{
        {"arc_4_10.graph", 8610, 17220, 4, 10, 10},
        {"arc_5_7.graph",  2976,  7440, 5,  7,  8},
        {"arc_5_8.graph",  6888, 17220, 5,  8,  9},
        {"arc_6_6.graph",  1820,  5460, 6,  6,  8},
        {"arc_6_7.graph",  5700, 17100, 6,  7,  6},
        {"arc_7_6.graph",  5676, 19866, 7,  6,  7},
    }};

    GraphData arc_4_10_g;
    int arc_passed = 0;
    for (const auto& spec : arcs) {
        fs::path ap = wdir / "arc_transitive" / spec.name;
        GraphData ag = load_graph(ap);
        if (!ag.parse_ok) {
            std::cerr << "FAIL: " << ag.parse_err << "\n";
            all_ok = false;
            continue;
        }
        if (std::string(spec.name) == "arc_4_10.graph") {
            arc_4_10_g = ag;
        }
        VerifyReport ar = analyze_graph(ag);
        print_report(ap.string(), ar);
        if (passes_arc_claim(ar, spec.n, spec.m, spec.deg, spec.diam, spec.girth)) {
            ++arc_passed;
        } else {
            std::cerr << "FAIL: " << spec.name << " failed arc-transitive check\n";
            all_ok = false;
        }
    }
    std::cout << "ARC-TRANSITIVE SUMMARY: " << arc_passed << "/6 PASSED\n";

    std::cout << "\n=== 4. Six Hostile Negative Controls ===\n";
    int neg_rejected = 0;

    auto remove_edge = [](GraphData& gd, int u, int v) {
        auto it = std::find_if(gd.raw_edges.begin(), gd.raw_edges.end(),
                               [u, v](const auto& e) {
                                   return (e.first == u && e.second == v) ||
                                          (e.first == v && e.second == u);
                               });
        if (it != gd.raw_edges.end()) gd.raw_edges.erase(it);
        gd.m = static_cast<long long>(gd.raw_edges.size());
    };

    // Control 1: remove 1 edge (0, 1152)
    {
        GraphData c1 = bin_g;
        remove_edge(c1, 0, 1152);
        VerifyReport r1 = analyze_graph(c1);
        bool rejected = !passes_bipartite_8_5_claim(r1) && (r1.min_deg == 7);
        std::cout << "ctrl1_remove_1_edge: deg=[" << r1.min_deg << "," << r1.max_deg
                  << "] diameter=" << r1.diameter
                  << " -> " << (rejected ? "REJECTED (expected)" : "UNEXPECTED PASS") << "\n";
        if (rejected) ++neg_rejected; else all_ok = false;
    }

    // Control 2: 2-edge bipartite switch preserving 8-regularity and bipartiteness
    {
        GraphData c2 = bin_g;
        remove_edge(c2, 0, 1152);
        remove_edge(c2, 2, 1165);
        c2.raw_edges.emplace_back(0, 1165);
        c2.raw_edges.emplace_back(2, 1152);
        c2.m = static_cast<long long>(c2.raw_edges.size());
        VerifyReport r2 = analyze_graph(c2);
        long long d6 = (r2.dist_hist.size() > 6) ? r2.dist_hist[6] : 0;
        bool rejected = !passes_bipartite_8_5_claim(r2) && r2.is_simple &&
                        r2.min_deg == 8 && r2.max_deg == 8 &&
                        r2.is_bipartite && r2.diameter == 6 && d6 == 512;
        std::cout << "ctrl2_bip_switch: deg=[" << r2.min_deg << "," << r2.max_deg
                  << "] bipartite=" << r2.is_bipartite
                  << " diameter=" << r2.diameter << " pairs_at_d6=" << d6
                  << " -> " << (rejected ? "REJECTED (expected)" : "UNEXPECTED PASS") << "\n";
        if (rejected) ++neg_rejected; else all_ok = false;
    }

    // Control 3a: add an intra-part odd edge (0, 1)
    {
        GraphData c3a = bin_g;
        c3a.raw_edges.emplace_back(0, 1);
        c3a.m = static_cast<long long>(c3a.raw_edges.size());
        VerifyReport r3a = analyze_graph(c3a);
        bool rejected = !passes_bipartite_8_5_claim(r3a) && !r3a.is_bipartite &&
                        r3a.odd_edges > 0;
        std::cout << "ctrl3a_add_odd_edge: bipartite=" << r3a.is_bipartite
                  << " odd_edges=" << r3a.odd_edges
                  << " deg=[" << r3a.min_deg << "," << r3a.max_deg << "]"
                  << " -> " << (rejected ? "REJECTED (expected)" : "UNEXPECTED PASS") << "\n";
        if (rejected) ++neg_rejected; else all_ok = false;
    }

    // Control 3b: degree-preserving switch introducing odd edges
    {
        GraphData c3b = bin_g;
        remove_edge(c3b, 0, 1152);
        remove_edge(c3b, 1, 1153);
        c3b.raw_edges.emplace_back(0, 1);
        c3b.raw_edges.emplace_back(1152, 1153);
        c3b.m = static_cast<long long>(c3b.raw_edges.size());
        VerifyReport r3b = analyze_graph(c3b);
        bool rejected = !passes_bipartite_8_5_claim(r3b) && r3b.is_simple &&
                        r3b.min_deg == 8 && r3b.max_deg == 8 &&
                        !r3b.is_bipartite && r3b.odd_edges > 0;
        std::cout << "ctrl3b_deg_preserving_odd_cycle: deg=[" << r3b.min_deg << "," << r3b.max_deg
                  << "] bipartite=" << r3b.is_bipartite
                  << " odd_edges=" << r3b.odd_edges
                  << " -> " << (rejected ? "REJECTED (expected)" : "UNEXPECTED PASS") << "\n";
        if (rejected) ++neg_rejected; else all_ok = false;
    }

    // Control 4: duplicate edge (0, 1152)
    {
        GraphData c4 = bin_g;
        c4.raw_edges.emplace_back(0, 1152);
        c4.m = static_cast<long long>(c4.raw_edges.size());
        VerifyReport r4 = analyze_graph(c4);
        bool rejected = !passes_bipartite_8_5_claim(r4) && !r4.is_simple && r4.dup_edges == 1;
        std::cout << "ctrl4_dup_edge: simple=" << r4.is_simple
                  << " dups=" << r4.dup_edges
                  << " -> " << (rejected ? "REJECTED (expected)" : "UNEXPECTED PASS") << "\n";
        if (rejected) ++neg_rejected; else all_ok = false;
    }

    // Control 5: corrupt permutation in arc_4_10.graph
    {
        GraphData c5 = arc_4_10_g;
        std::swap(c5.perms[0][0], c5.perms[0][1]);
        VerifyReport r5 = analyze_graph(c5);
        bool rejected = !passes_arc_claim(r5, 8610, 17220, 4, 10, 10) &&
                        !r5.perms_valid && !r5.arc_transitive;
        std::cout << "ctrl5_corrupt_arc_perm: perms_valid=" << r5.perms_valid
                  << " arc_transitive=" << r5.arc_transitive
                  << " -> " << (rejected ? "REJECTED (expected)" : "UNEXPECTED PASS") << "\n";
        if (rejected) ++neg_rejected; else all_ok = false;
    }

    std::cout << "NEGATIVE CONTROLS: " << neg_rejected << "/6 REJECTED\n";
    std::cout << "\nOVERALL SUITE STATUS: " << (all_ok ? "ALL CHECKS PASSED" : "FAILED") << "\n";
    return all_ok ? 0 : 1;
}

int main(int argc, char** argv) {
    if (argc == 1) {
        return run_suite("witnesses");
    }
    std::string arg1 = argv[1];
    if (arg1 == "--suite") {
        fs::path dir = (argc >= 3) ? fs::path(argv[2]) : fs::path("witnesses");
        return run_suite(dir);
    }
    if (fs::is_directory(arg1)) {
        return run_suite(fs::path(arg1));
    }

    GraphData g = load_graph(arg1);
    if (!g.parse_ok) {
        std::cerr << "FAIL: " << g.parse_err << "\n";
        return 1;
    }
    VerifyReport r = analyze_graph(g);
    print_report(arg1, r);
    bool ok = r.is_simple && r.is_connected && (r.p == 0 || r.perms_valid);
    return ok ? 0 : 1;
}
