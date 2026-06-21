// Graph.cpp
#include "Graph.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <unordered_set>

using namespace std;

static const double EARTH_RADIUS_KM = 6371.0;
static const double MY_PI = 3.14159265358979323846;

static double toRadian(double d) {
    return d * MY_PI/180.0; 
}

double haversineKm(double lat1, double lon1, double lat2, double lon2) {
    double p1 = toRadian(lat1);
    double p2 = toRadian(lat2);
    double dphi = toRadian(lat2-lat1);
    double dlmb = toRadian(lon2-lon1);
    double a = sin(dphi/2) * sin(dphi/2) + cos(p1) * cos(p2) * sin(dlmb/2) * sin(dlmb/2);
    return 2 * EARTH_RADIUS_KM * asin(sqrt(a));
}

// Split one CSV line, honouring double-quoted fields (which may contain commas)
// and stripping a trailing carriage return.
static vector<string> parseCsv(const string& line) {
    vector<string> out;
    string cur;
    bool inq = false;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '\r') continue;
        if (inq) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; ++i; }
                else inq = false;
            } else cur += c;
        } else {
            if (c == '"') inq = true;
            else if (c == ',') { out.push_back(cur); cur.clear(); }
            else cur += c;
        }
    }
    out.push_back(cur);
    return out;
}

static bool parseDouble(const string& s, double& out) {
    try { size_t p; out = stod(s, &p); return true; }
    catch (...) { return false; }
}

int Graph::id(const string& code) const {
    auto it = codeToId.find(code);
    return it == codeToId.end() ? -1 : it->second;
}

long Graph::numEdges() const {
    long n = 0;
    for (const auto& v : adj) n += (long)v.size();
    return n;
}

int Graph::addAirport(const Airport& a) {
    auto it = codeToId.find(a.code);
    if (it != codeToId.end()) return it->second;
    int newId = (int)airports.size();
    codeToId.emplace(a.code, newId);
    airports.push_back(a);
    adj.emplace_back();
    return newId;
}

void Graph::addEdge(int u, int v) {
    // Distance-weighted directed edge; duplicates collapse (same geography).
    const Airport& a = airports[u];
    const Airport& b = airports[v];
    adj[u].push_back({v, haversineKm(a.lat, a.lon, b.lat, b.lon)});
}

vector<int> Graph::degrees() const {
    vector<int> deg(airports.size(), 0);
    for (int u = 0; u < (int)adj.size(); ++u) {
        deg[u] += (int)adj[u].size();              // outgoing
        for (const Edge& e : adj[u]) deg[e.to]++;  // incoming
    }
    return deg;
}

Graph Graph::load(const string& airportsPath, const string& routesPath) {
    Graph g;

    // 1) Read all airports with a valid IATA code and coordinates into a temp map.
    unordered_map<string, Airport> known;
    {
        ifstream f(airportsPath);
        string line;
        while (getline(f, line)) {
            auto col = parseCsv(line);
            if (col.size() < 8) continue;
            string code = col[4];
            if (!code.empty() && code.back() == '\r') code.pop_back();
            if (code.size() != 3 ||
            !all_of(code.begin(), code.end(), [](char c){ return isalpha((unsigned char)c); }))
                continue;
            double lat, lon;
            if (!parseDouble(col[6], lat) || !parseDouble(col[7], lon)) continue;
            if (!known.count(code))
            known[code] = Airport{code, col[2], col[3], lat, lon};
        }
    }

    // 2) Add a directed edge for each non-stop route whose endpoints are known.
    //    Only airports that appear in a route are added to the graph.
    unordered_set<long long> seen;   // edge dedup
    {
        ifstream f(routesPath);
        string line;
        while (getline(f, line)) {
            auto col = parseCsv(line);
            if (col.size() < 9) continue;
            string src = col[2], dst = col[4], stops = col[7];
            if (!src.empty() && src.back() == '\r') src.pop_back();
            if (!dst.empty() && dst.back() == '\r') dst.pop_back();
            if (!stops.empty() && stops.back() == '\r') stops.pop_back();
            if (stops != "0") continue;             // direct flights only
            auto su = known.find(src);
            auto sv = known.find(dst);
            if (su == known.end() || sv == known.end()) continue;
            int u = g.addAirport(su->second);
            int v = g.addAirport(sv->second);
            long long key = (long long)u * 1000000LL + v;
            if (seen.insert(key).second) g.addEdge(u, v);
        }
    }

    return g;
}
