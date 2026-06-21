#include <cstdarg>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "Graph.hpp"
#include "Algorithms.hpp"
#include "UnionFind.hpp"
#include "SvgWriter.hpp"

static const double DEFAULT_PENALTY_KM = 2000.0;

static std::string fmtStr(const char* fmt, ...) {
    char buf[1024];
    std::va_list ap; va_start(ap, fmt);
    std::vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    return std::string(buf); //cosmetics
}

static std::string commas(long v) {
    std::string s = std::to_string(v), o;
    int c = 0;
    for (int i = (int)s.size() - 1; i >= 0; --i) { o += s[i]; if (++c % 3 == 0 && i > 0) o += ','; }
    std::reverse(o.begin(), o.end());
    return o; //cosmetics
}

static std::string routeString(const Graph& g, const std::vector<int>& path) {
    if (path.empty()) return "(no route found)";
    std::string s;
    for (std::size_t i = 0; i < path.size(); ++i) { if (i) s += " -> "; s += g.airports[path[i]].code; }
    return s;
} //cosmetics

static std::string formatQuery(const Graph& g, int s, int t, double penalty,
                               const std::vector<RouteResult>& rs) {
    std::string o;
    o += fmtStr("Query: %s (%s) -> %s (%s)   (layover penalty = %.0f km)\n",
                g.airports[s].code.c_str(), g.airports[s].city.c_str(),
                g.airports[t].code.c_str(), g.airports[t].city.c_str(), penalty);
    o += std::string(76, '-') + "\n";
    o += fmtStr("%-22s%7s%14s%14s%10s\n", "Algorithm", "Stops", "Dist (km)", "Cost (km)", "Explored");
    o += std::string(76, '-') + "\n";
    for (const auto& r : rs) {
        if (r.found)
            o += fmtStr("%-22s%7d%14s%14s%10ld\n", r.algorithm.c_str(), r.stops,
                        commas(std::lround(r.dist_km)).c_str(),
                        commas(std::lround(r.cost)).c_str(), r.explored);
        else
            o += fmtStr("%-22s%7s%14s%14s%10ld\n", r.algorithm.c_str(), "-", "-", "-", r.explored);
    }
    o += "\n";
    for (const auto& r : rs) o += "  " + r.algorithm + std::string(22 - r.algorithm.size(), ' ')
                                 + ": " + routeString(g, r.path) + "\n";
    return o;
}

static std::vector<RouteResult> runQuery(const Graph& g, int s, int t, double penalty) {
    return { bfs(g, s, t, penalty), dijkstra(g, s, t, penalty), aStar(g, s, t, penalty) };
}

static std::vector<int> largestComponent(const Graph& g) {
    UnionFind uf(g.numVertices());
    for (int u = 0; u < (int)g.adj.size(); ++u)
        for (const Edge& e : g.adj[u]) uf.unite(u, e.to);     // undirected reachability
    std::map<int, int> size;
    for (int i = 0; i < g.numVertices(); ++i) size[uf.find(i)]++;
    int best = -1, bestRoot = -1;
    for (auto& kv : size) if (kv.second > best) { best = kv.second; bestRoot = kv.first; }
    std::vector<int> comp;
    for (int i = 0; i < g.numVertices(); ++i) if (uf.find(i) == bestRoot) comp.push_back(i);
    return comp;
}

// Find an O-D pair where the shortest-distance route uses MORE stops than the
// fewest-stops route, so raising the penalty visibly flips it.
static std::pair<int,int> findKnobExample(const Graph& g, const std::vector<int>& comp) {
    std::mt19937 rng(7);
    std::uniform_int_distribution<int> pick(0, (int)comp.size() - 1);
    std::pair<int,int> fallback(-1, -1);
    for (int it = 0; it < 6000; ++it) {
        int s = comp[pick(rng)], t = comp[pick(rng)];
        if (s == t) continue;
        RouteResult d0 = dijkstra(g, s, t, 0.0);
        RouteResult dB = dijkstra(g, s, t, 12000.0);
        if (d0.found && dB.found && d0.stops > dB.stops) return {s, t};
        if (fallback.first < 0 && d0.found && dB.found && d0.path != dB.path) fallback = {s, t};
    }
    return fallback;
}

struct EvalStats {
    int nPairs = 0; double penalty = 0;
    double avgExplored[3] = {0, 0, 0};   // BFS, Dijkstra, A*
    double speedup = 0; int mismatches = 0;
    int differ = 0; double differPct = 0, avgExtraDist = 0, avgStopsSaved = 0;
    std::vector<double> extraDist;
};

static EvalStats evaluate(const Graph& g, const std::vector<int>& comp,
                          int nPairs, double penalty, unsigned seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> pick(0, (int)comp.size() - 1);
    EvalStats st; st.penalty = penalty;
    double sumB = 0, sumD = 0, sumA = 0, sumExtra = 0, sumSaved = 0;
    int samples = 0;
    while (samples < nPairs) {
        int s = comp[pick(rng)], t = comp[pick(rng)];
        if (s == t) continue;
        RouteResult rb = bfs(g, s, t, penalty);
        RouteResult rd = dijkstra(g, s, t, penalty);
        RouteResult ra = aStar(g, s, t, penalty);
        if (!(rb.found && rd.found && ra.found)) continue;
        ++samples;
        sumB += rb.explored; sumD += rd.explored; sumA += ra.explored;
        if (std::fabs(ra.cost - rd.cost) > 1e-6) st.mismatches++;
        RouteResult rt = dijkstra(g, s, t, 0.0);     // shortest distance
        if (rb.path != rt.path) {
            st.differ++;
            st.extraDist.push_back(rb.dist_km - rt.dist_km);
            sumExtra += (rb.dist_km - rt.dist_km);
            sumSaved += (rt.stops - rb.stops);
        }
    }
    st.nPairs = samples;
    st.avgExplored[0] = sumB / samples;
    st.avgExplored[1] = sumD / samples;
    st.avgExplored[2] = sumA / samples;
    st.speedup = st.avgExplored[2] > 0 ? st.avgExplored[1] / st.avgExplored[2] : 0;
    st.differPct = 100.0 * st.differ / samples;
    st.avgExtraDist = st.differ ? sumExtra / st.differ : 0;
    st.avgStopsSaved = st.differ ? sumSaved / st.differ : 0;
    return st;
}

static int runInteractive(const Graph& g) {
    std::cout << "Loaded " << commas(g.numVertices()) << " airports, "
              << commas(g.numEdges()) << " routes.\n";
    std::cout << "Enter a query: ORIGIN DEST [penalty_km].  e.g.  ALA JFK 2000\n"
                 "Type 'quit' to exit.\n";
    std::string line;
    while (true) {
        std::cout << "\n> " << std::flush;
        if (!std::getline(std::cin, line)) break;
        std::istringstream iss(line);
        std::string a, b; double penalty = DEFAULT_PENALTY_KM;
        if (!(iss >> a)) continue;
        if (a == "quit" || a == "q") break;
        if (!(iss >> b)) { std::cout << "  need an origin and a destination.\n"; continue; }
        iss >> penalty;
        for (auto& c : a) c = std::toupper((unsigned char)c);
        for (auto& c : b) c = std::toupper((unsigned char)c);
        int s = g.id(a), t = g.id(b);
        if (s < 0) { std::cout << "  unknown airport: " << a << "\n"; continue; }
        if (t < 0) { std::cout << "  unknown airport: " << b << "\n"; continue; }
        auto rs = runQuery(g, s, t, penalty);
        std::cout << "\n" << formatQuery(g, s, t, penalty, rs);
        std::string fn = "outputs/route_" + a + "_" + b + ".svg";
        svg::writeNetworkWithRoute(g, rs[1].path, fn,
                                   "Least-cost route " + a + " -> " + b);
        std::cout << "  map written: " << fn << "\n";
    }
    std::cout << "bye.\n";
    return 0;
}

static int runBatch(const Graph& g) {
    std::ofstream rf("outputs/results.txt");
    auto P = [&](const std::string& s){ std::cout << s; rf << s; };

    P(std::string(78, '=') + "\n");
    P("FLIGHT NETWORK ROUTING  --  OpenFlights (C++)\n");
    P(std::string(78, '=') + "\n");
    P(fmtStr("Airports in network (with >=1 route): %s\n", commas(g.numVertices()).c_str()));
    P(fmtStr("Directed edges (unique non-stop routes): %s\n", commas(g.numEdges()).c_str()));

    std::vector<int> comp = largestComponent(g);
    P(fmtStr("Largest connected component: %s airports (%.1f%% of network)\n\n",
             commas((long)comp.size()).c_str(), 100.0 * comp.size() / g.numVertices()));

    P(std::string(78, '=') + "\n");
    P("EXAMPLE QUERIES\n");
    P(std::string(78, '=') + "\n");
    const char* cand[][2] = {{"ALA","JFK"},{"ALA","LHR"},{"JFK","SIN"},
                             {"GRU","HND"},{"LAX","SYD"},{"CDG","NRT"}};
    int headS = -1, headT = -1; std::vector<int> headPath;
    for (auto& c : cand) {
        int s = g.id(c[0]), t = g.id(c[1]);
        if (s < 0 || t < 0) continue;
        auto rs = runQuery(g, s, t, DEFAULT_PENALTY_KM);
        bool all = rs[0].found && rs[1].found && rs[2].found;
        if (!all) continue;
        P(formatQuery(g, s, t, DEFAULT_PENALTY_KM, rs) + "\n");
        if (headS < 0) { headS = s; headT = t; headPath = rs[1].path; }
    }

    P(std::string(78, '=') + "\n");
    P("THE LAYOVER-PENALTY KNOB  (same route, different priorities)\n");
    P(std::string(78, '=') + "\n");
    auto knob = findKnobExample(g, comp);
    if (knob.first >= 0) {
        int s = knob.first, t = knob.second;
        P(fmtStr("Origin -> destination: %s (%s) -> %s (%s)\n\n",
                 g.airports[s].code.c_str(), g.airports[s].city.c_str(),
                 g.airports[t].code.c_str(), g.airports[t].city.c_str()));
        for (double pen : {0.0, 2000.0, 12000.0}) {
            RouteResult r = dijkstra(g, s, t, pen);
            P(fmtStr("  penalty = %6.0f km  ->  %d stop(s), %s km flown  |  %s\n",
                     pen, r.stops, commas(std::lround(r.dist_km)).c_str(),
                     routeString(g, r.path).c_str()));
        }
        P("\n  Raising the penalty makes the planner fly extra km to drop a layover:\n"
          "  the 'one long flight vs. two short ones' decision, made tunable.\n");
    }
    P("\n");

    P(std::string(78, '=') + "\n");
    P("EVALUATION\n");
    P(std::string(78, '=') + "\n");
    EvalStats st = evaluate(g, comp, 600, DEFAULT_PENALTY_KM, 42);
    P(fmtStr("Evaluation over %d random connected pairs (penalty = %.0f km)\n", st.nPairs, st.penalty));
    P(std::string(70, '-') + "\n");
    P("(A) Average vertices explored per query:\n");
    P(fmtStr("      %-10s: %8.1f\n", "BFS", st.avgExplored[0]));
    P(fmtStr("      %-10s: %8.1f\n", "Dijkstra", st.avgExplored[1]));
    P(fmtStr("      %-10s: %8.1f\n", "A*", st.avgExplored[2]));
    P(fmtStr("      -> A* explores %.2fx fewer vertices than Dijkstra for the same cost.\n\n", st.speedup));
    P("(B) Correctness check:\n");
    P(fmtStr("      A*-vs-Dijkstra cost mismatches: %d of %d  (0 confirms admissibility)\n\n",
             st.mismatches, st.nPairs));
    P("(C) Fewest-stops vs shortest-distance trade-off:\n");
    P(fmtStr("      The two routes differ on %.1f%% of pairs.\n", st.differPct));
    P(fmtStr("      When they differ, the fewest-stops route saves %.2f layovers on average,\n",
             st.avgStopsSaved));
    P(fmtStr("      but flies %s extra km.\n\n", commas(std::lround(st.avgExtraDist)).c_str()));

    P(std::string(78, '=') + "\n");
    P("FIGURES\n");
    P(std::string(78, '=') + "\n");
    std::string title = headS >= 0
        ? "Flight network: least-cost route " + g.airports[headS].code + " -> " + g.airports[headT].code
        : "Flight network";
    svg::writeNetworkWithRoute(g, headPath, "outputs/flight_network_route.svg", title);
    svg::writeHubCentrality(g, "outputs/hub_centrality.svg", 15);
    svg::writeBarChart("outputs/eval_explored.svg", "Search effort: A* explores fewer vertices",
                       {"BFS", "Dijkstra", "A*"},
                       {st.avgExplored[0], st.avgExplored[1], st.avgExplored[2]},
                       "Average vertices explored per query");
    svg::writeHistogram("outputs/eval_tradeoff.svg", "Cost of choosing fewer layovers",
                        st.extraDist, 24, "Extra distance of fewest-stops route (km)",
                        "Number of city pairs");
    P("Saved: flight_network_route.svg, hub_centrality.svg, eval_explored.svg, eval_tradeoff.svg\n");
    P("Saved transcript: results.txt\n");
    return 0;
}

int main(int argc, char** argv) {
    std::string airports = "data/airports.dat", routes = "data/routes.dat";
    bool interactive = false;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--interactive" || a == "-i") interactive = true;
    }
    Graph g = Graph::load(airports, routes);
    if (g.numVertices() == 0) {
        std::cerr << "Failed to load data (run from the project root).\n";
        return 1;
    }
    return interactive ? runInteractive(g) : runBatch(g);
}
