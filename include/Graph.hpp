#pragma once
#include <string>
#include <vector>
#include <unordered_map>

struct Airport {
    std::string code, city, country;
    double lat = 0.0, lon = 0.0;
};

struct Edge {
    int    to;
    double dist_km;
};

double haversineKm(double lat1, double lon1, double lat2, double lon2);

class Graph {
public:
    std::vector<Airport>             airports;  
    std::vector<std::vector<Edge>>   adj;       
    std::unordered_map<std::string,int> codeToId;

    int  id(const std::string& code) const;             //-1 if unknown
    int  numVertices() const { return (int)airports.size(); }
    long numEdges() const;
    std::vector<int> degrees() const;                   

    //load only airports that take part in at least one non-stop route.
    static Graph load(const std::string& airportsPath, const std::string& routesPath);

private:
    int  addAirport(const Airport& a);
    void addEdge(int u, int v);                         
};
