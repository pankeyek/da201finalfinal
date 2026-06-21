#include "Algorithms.hpp"
#include "MinHeap.hpp"
#include <algorithm>
#include <limits>
#include <queue>

using namespace std;

static const double INF = numeric_limits<double>::infinity(); //anything is better than infinity

static vector<int> reconstruct(const vector<int>& parent, int source, int target) {
    vector<int> path;
    int cur = target; //retrace the steps starting from the end
    while (cur != -1) { //cycle until there's no parent(s)
        path.push_back(cur);
        if (cur == source) { //once we get to the start, break
            break;
        }
        cur = parent[cur];
    }
    if (path.empty() || path.back() != source) { //if there's no path or the path leads to the wrong source, return nothing
        return {};
    }
    reverse(path.begin(), path.end()); 
    return path;
}

static double edgeDist(const Graph& g, int u, int v) {
    for (const Edge& e : g.adj[u]) {
        if (e.to == v) {
            return e.dist_km;
        }
    }
    return 0.0;
}

void pathMetrics(const Graph& g, const vector<int>& path, double penalty,
                 int& stops, double& dist_km, double& cost) {
    if (path.size() < 2) {
        stops = 0;
        dist_km = 0.0;
        if (path.empty()) {
            cost = INF;
        } //no point in checking a path that is empty
        else {
            cost = 0.0; //the source airport and the target airport are the same airports, which is weird
        }
        return;
    }
    double d = 0.0;
    for (size_t i = 0; i < path.size()-1; ++i) {
        d += edgeDist(g, path[i], path[i + 1]); //just add the distances until all the elements are exhausted, nothing special
    }
    stops = (int)path.size() - 2; //the whole path minus source minus target
    dist_km = d;
    cost = d + penalty * stops;  //lots of layovers is A HELL with all the jetlags and passport checks, so it's punished
    //the distance is punished cause well ughh it's obvious no?
}

static RouteResult makeResult(const Graph& g, const string& name,
                              const vector<int>& path, double penalty, long explored) {
    RouteResult r;
    r.algorithm = name;
    r.explored = explored;
    if (path.empty() == false) {
        r.found = true;
        r.path = path;
        pathMetrics(g, path, penalty, r.stops, r.dist_km, r.cost);
    }
    return r;
}         //yay send the results

RouteResult bfs(const Graph& g, int source, int target, double penalty) {
    const string name = "BFS (fewest stops)";
    if (source < 0 || target < 0) {
        return makeResult(g, name, {}, penalty, 0);
    } //again, had to be reminded by AI that some airports simply suck
    if (source == target) {
        return makeResult(g, name, {source}, penalty, 0); //bruh who would even ask this, be fr. why should i consider cases as dumb as this?!
    }

    vector<char> visited(g.numVertices(), 0); //gotta see if the airport has already been visited. initially, obviously, hasn't
    vector<int>  parent(g.numVertices(), -1); //airport's parent (initially -1)
    queue<int>   q; //queue! first in, first out - perfect for bfs. a stack would be good for dfs.
    visited[source] = 1; //obviously, the source is the first visited airport
    q.push(source); //first in!
    long explored = 0;
    bool reached = false;
    while (!q.empty()) {
        int u = q.front();
        q.pop();
        ++explored;
        if (u == target) { //yayyy we got it
            reached = true;
            break;
        }
        for (const Edge& e : g.adj[u]) {
            if (visited[e.to] == false) {
                visited[e.to] = 1; //initially was 0
                parent[e.to] = u; //initially was -1
                q.push(e.to); //in!
            }
        }
    }
    vector<int> path;
    if (reached) {
        path = reconstruct(parent, source, target);
    }
    else {
        path = vector<int>{}; //if we did not reach the target, then the path is empty
    }
    return makeResult(g, name, path, penalty, explored);
}

RouteResult dijkstra(const Graph& g, int source, int target, double penalty) {
    const string name = "Dijkstra (no layovers)";
    if (source < 0 || target < 0) return makeResult(g, name, {}, penalty, 0);

    vector<double> dist(g.numVertices(), INF); //minimum distance. initially infinitely large cause idk any distances
    vector<int>    parent(g.numVertices(), -1);  //airport's parent (initially -1)
    vector<char>   done(g.numVertices(), 0);  //the airports which got their distance calculated fully and completely. there is no chance for them to get better
    MinHeap heap;  //now i gotta use a MinHeap instead of a queue cause it's not FIFO, it's WHOEVER HAS THE BETS PRIORITY FIRST OUT
    dist[source] = 0.0;  //obviously
    heap.push(0.0, source); //first in!
    long explored = 0;
    bool reached = false;

    while (!heap.empty()) {
        HeapEntry top = heap.pop();
        int u = top.node;
        if (done[u]) {  //we already know, we don't care, skip
            continue;
        } else {
            done[u] = 1; //we know NOW, so we gotta remember for the future
        }
        ++explored;
        if (u == target) {
            reached = true;
            break;
        }
        for (const Edge& e : g.adj[u]) {
            double step;
            if (u == source) {
                step = e.dist_km + 0.0; //we're still at the source, no point in penaltying
            }
            else {
                step = e.dist_km + penalty; //a layover? not cool, penalty
            }
            double nd = dist[u] + step;  //POTENTIAL HYPOTHETICAL POSSIBLE distance to the next airport
            if (nd < dist[e.to]) {  //we have to see if the potential distance is better than what we already have
                dist[e.to] = nd;  //it is better, so we accept it
                parent[e.to] = u;
                heap.push(nd, e.to);
            }
        }
    }
    vector<int> path;
    if (reached) {
        path = reconstruct(parent, source, target);
    }
    else {
        path = vector<int>{}; //same thing as with bfs
    }
    return makeResult(g, name, path, penalty, explored);
}

static double heuristicKm(const Graph& g, int node, int target) {
    const Airport& a = g.airports[node];
    const Airport& b = g.airports[target];
    return haversineKm(a.lat, a.lon, b.lat, b.lon);  //how do you like that, flat earthers??
}

RouteResult aStar(const Graph& g, int source, int target, double penalty) {
    const string name = "A* (cheapest)";
    if (source < 0 || target < 0) {  //learned my lesson
        return makeResult(g, name, {}, penalty, 0);
    }
    vector<double> gscore(g.numVertices(), INF);  //any scores is better than infinity
    vector<int>    parent(g.numVertices(), -1);  //everyone is an orphan initially
    vector<char>   done(g.numVertices(), 0);
    MinHeap heap;
    gscore[source] = 0.0;  //the priority now is gscore
    heap.push(heuristicKm(g, source, target), source);  //instead of a zero, the heuristic is added - i guess it's the only difference...
    //...from Dijkstra
    long explored = 0;
    bool reached = false;

    while (heap.empty() == false) {
        HeapEntry top = heap.pop();
        int u = top.node;
        if (done[u]) {
            continue;    //same as Dijkstra, boring, skip
        } else {
            done[u] = 1;   //same as Dijkstra, next we see it, it'll be boring
        }
        ++explored;
        if (u == target) { //found it
            reached = true;
            break; 
        }
        for (const Edge& e : g.adj[u]) {
            double step = e.dist_km + (u != source ? penalty : 0.0);
            double ng = gscore[u] + step;  //instead of new potential distance like in Dijkstra, A* uses new potential gscore
            //honestly, the same concept
            if (ng < gscore[e.to]) { //is it better?
                gscore[e.to] = ng;  //if it is, it is accepted
                parent[e.to] = u;
                heap.push(ng + heuristicKm(g, e.to, target), e.to);
            }
        }
    }
    vector<int> path;
    if (reached) {
        path = reconstruct(parent, source, target);
    }
    else {
        path = vector<int>{}; //same thing as with bfs
    }
    return makeResult(g, name, path, penalty, explored);
}
