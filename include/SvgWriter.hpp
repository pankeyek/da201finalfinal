#pragma once
#include <string>
#include <vector>
#include "Graph.hpp"

namespace svg {

void writeNetworkWithRoute(const Graph& g, const std::vector<int>& path,
                           const std::string& filename, const std::string& title);

void writeHubCentrality(const Graph& g, const std::string& filename, int topN = 15);

void writeBarChart(const std::string& filename, const std::string& title,
                   const std::vector<std::string>& labels,
                   const std::vector<double>& values, const std::string& yLabel);

void writeHistogram(const std::string& filename, const std::string& title,
                    const std::vector<double>& data, int bins,
                    const std::string& xLabel, const std::string& yLabel);

}  // namespace svg
