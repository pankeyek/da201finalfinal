#pragma once
#include <string>
#include <vector>
#include "Graph.hpp"

using namespace std;

struct RouteResult {
    string      algorithm; //which algo is used
    vector<int> path;      //airports
    bool             found = false;
    int              stops = 0;  //again, airports, but the ones inbetween
    double           dist_km = 0.0;   //distance in km. will have to be calculated manually cause not included in the dataset
    double           cost = 0.0;    //directly proportional to distance and the number of layovers
    long             explored = 0;   //how many steps the algo took. preferably minimized. expect A* to have the smallest value here
};

void pathMetrics(const Graph& g, const vector<int>& path, double penalty,
                 int& stops, double& dist_km, double& cost);

RouteResult bfs(const Graph& g, int source, int target, double penalty = 0.0);
RouteResult dijkstra      (const Graph& g, int source, int target, double penalty = 0.0);
RouteResult aStar         (const Graph& g, int source, int target, double penalty = 0.0);
