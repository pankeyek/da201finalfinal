// SvgWriter.cpp
#include "SvgWriter.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace svg {

static std::string esc(const std::string& s) {
    std::string o;
    for (char c : s) {
        switch (c) {
            case '&': o += "&amp;"; break;
            case '<': o += "&lt;"; break;
            case '>': o += "&gt;"; break;
            case '"': o += "&quot;"; break;
            case '\'': o += "&#39;"; break;
            default: o += c;
        }
    }
    return o;
}

static std::string fmt(double v, int dec = 0) {
    std::ostringstream os;
    os.setf(std::ios::fixed);
    os.precision(dec);
    os << v;
    return os.str();
}

// ----- world map with one highlighted route ------------------------------------------
void writeNetworkWithRoute(const Graph& g, const std::vector<int>& path,
                           const std::string& filename, const std::string& title) {
    const double W = 1600, MAP_TOP = 44, MAP_H = 800, H = MAP_TOP + MAP_H + 8;
    auto X = [&](double lon){ return (lon + 180.0) / 360.0 * W; };
    auto Y = [&](double lat){ return MAP_TOP + (90.0 - lat) / 180.0 * MAP_H; };

    std::ofstream f(filename);
    f << "<svg xmlns='http://www.w3.org/2000/svg' width='" << W << "' height='" << H
      << "' viewBox='0 0 " << W << " " << H << "'>\n";
    f << "<rect width='" << W << "' height='" << H << "' fill='white'/>\n";
    f << "<text x='" << W/2 << "' y='28' text-anchor='middle' font-family='sans-serif' "
         "font-size='22' font-weight='bold' fill='#2c2c2a'>" << esc(title) << "</text>\n";

    // faint edges
    f << "<g stroke='#c9c7be' stroke-width='0.25' opacity='0.5'>\n";
    for (int u = 0; u < (int)g.adj.size(); ++u) {
        const Airport& a = g.airports[u];
        double ax = X(a.lon), ay = Y(a.lat);
        for (const Edge& e : g.adj[u]) {
            const Airport& b = g.airports[e.to];
            f << "<line x1='" << fmt(ax,1) << "' y1='" << fmt(ay,1)
              << "' x2='" << fmt(X(b.lon),1) << "' y2='" << fmt(Y(b.lat),1) << "'/>";
        }
        f << "\n";
    }
    f << "</g>\n";

    // airports
    f << "<g fill='#555550' opacity='0.45'>\n";
    for (const Airport& a : g.airports)
        f << "<circle cx='" << fmt(X(a.lon),1) << "' cy='" << fmt(Y(a.lat),1) << "' r='1.4'/>";
    f << "\n</g>\n";

    // highlighted route
    if (path.size() >= 2) {
        f << "<polyline fill='none' stroke='#d85a30' stroke-width='2.6' points='";
        for (int id : path) f << fmt(X(g.airports[id].lon),1) << "," << fmt(Y(g.airports[id].lat),1) << " ";
        f << "'/>\n";
        for (int id : path) {
            const Airport& a = g.airports[id];
            f << "<circle cx='" << fmt(X(a.lon),1) << "' cy='" << fmt(Y(a.lat),1)
              << "' r='5' fill='#d85a30' stroke='white' stroke-width='1'/>";
            f << "<text x='" << fmt(X(a.lon)+6,1) << "' y='" << fmt(Y(a.lat)-6,1)
              << "' font-family='sans-serif' font-size='13' font-weight='bold' fill='#1f4e79'>"
              << esc(a.code) << "</text>\n";
        }
    }
    f << "</svg>\n";
}

// ----- horizontal bar chart of busiest airports --------------------------------------
void writeHubCentrality(const Graph& g, const std::string& filename, int topN) {
    std::vector<int> deg = g.degrees();
    std::vector<int> idx(deg.size());
    for (int i = 0; i < (int)idx.size(); ++i) idx[i] = i;
    std::partial_sort(idx.begin(), idx.begin() + std::min((size_t)topN, idx.size()), idx.end(),
                      [&](int a, int b){ return deg[a] > deg[b]; });
    int n = std::min(topN, (int)idx.size());
    int maxv = 1;
    for (int i = 0; i < n; ++i) maxv = std::max(maxv, deg[idx[i]]);

    const double W = 1200, H = 760, top = 72, bottom = 724, left = 250, right = 1140;
    double span = (bottom - top) / n, barH = span * 0.66;

    std::ofstream f(filename);
    f << "<svg xmlns='http://www.w3.org/2000/svg' width='" << W << "' height='" << H
      << "' viewBox='0 0 " << W << " " << H << "'>\n";
    f << "<rect width='" << W << "' height='" << H << "' fill='white'/>\n";
    f << "<text x='" << W/2 << "' y='40' text-anchor='middle' font-family='sans-serif' "
         "font-size='22' font-weight='bold' fill='#2c2c2a'>Top " << n
      << " hub airports by connectivity</text>\n";

    for (int i = 0; i < n; ++i) {
        int a = idx[i];
        double y = top + i * span;
        double bw = (double)deg[a] / maxv * (right - left);
        f << "<rect x='" << left << "' y='" << fmt(y,1) << "' width='" << fmt(bw,1)
          << "' height='" << fmt(barH,1) << "' fill='#1f4e79'/>\n";
        std::string lab = g.airports[a].code + "  " + g.airports[a].city;
        if (lab.size() > 22) lab = lab.substr(0, 22);
        f << "<text x='" << left - 10 << "' y='" << fmt(y + barH/2 + 4,1)
          << "' text-anchor='end' font-family='sans-serif' font-size='14' fill='#2c2c2a'>"
          << esc(lab) << "</text>\n";
        f << "<text x='" << fmt(left + bw + 6,1) << "' y='" << fmt(y + barH/2 + 4,1)
          << "' font-family='sans-serif' font-size='13' fill='#2c2c2a'>" << deg[a] << "</text>\n";
    }
    f << "<text x='" << (left + right)/2 << "' y='" << H - 16
      << "' text-anchor='middle' font-family='sans-serif' font-size='14' fill='#555550'>"
         "Total connections (incoming + outgoing routes)</text>\n";
    f << "</svg>\n";
}

// ----- vertical bar chart ------------------------------------------------------------
void writeBarChart(const std::string& filename, const std::string& title,
                   const std::vector<std::string>& labels,
                   const std::vector<double>& values, const std::string& yLabel) {
    const double W = 900, H = 580, top = 80, base = 480;
    int n = (int)values.size();
    double maxv = 1;
    for (double v : values) maxv = std::max(maxv, v);
    double slot = (W - 160) / n, barW = slot * 0.5;
    const char* colors[] = {"#c9c7be", "#1f4e79", "#1d9e75", "#d85a30"};

    std::ofstream f(filename);
    f << "<svg xmlns='http://www.w3.org/2000/svg' width='" << W << "' height='" << H
      << "' viewBox='0 0 " << W << " " << H << "'>\n";
    f << "<rect width='" << W << "' height='" << H << "' fill='white'/>\n";
    f << "<text x='" << W/2 << "' y='40' text-anchor='middle' font-family='sans-serif' "
         "font-size='20' font-weight='bold' fill='#2c2c2a'>" << esc(title) << "</text>\n";
    f << "<line x1='80' y1='" << base << "' x2='" << W - 40 << "' y2='" << base
      << "' stroke='#888780' stroke-width='1'/>\n";
    for (int i = 0; i < n; ++i) {
        double cx = 100 + i * slot + slot/2;
        double h = values[i] / maxv * (base - top);
        f << "<rect x='" << fmt(cx - barW/2,1) << "' y='" << fmt(base - h,1) << "' width='"
          << fmt(barW,1) << "' height='" << fmt(h,1) << "' fill='" << colors[i % 4] << "'/>\n";
        f << "<text x='" << fmt(cx,1) << "' y='" << base + 22 << "' text-anchor='middle' "
             "font-family='sans-serif' font-size='14' fill='#2c2c2a'>" << esc(labels[i]) << "</text>\n";
        f << "<text x='" << fmt(cx,1) << "' y='" << fmt(base - h - 8,1) << "' text-anchor='middle' "
             "font-family='sans-serif' font-size='13' fill='#2c2c2a'>" << fmt(values[i],0) << "</text>\n";
    }
    f << "<text x='20' y='" << (top + base)/2 << "' font-family='sans-serif' font-size='13' "
         "fill='#555550' transform='rotate(-90 20 " << (top+base)/2 << ")' text-anchor='middle'>"
      << esc(yLabel) << "</text>\n";
    f << "</svg>\n";
}

// ----- histogram ---------------------------------------------------------------------
void writeHistogram(const std::string& filename, const std::string& title,
                    const std::vector<double>& data, int bins,
                    const std::string& xLabel, const std::string& yLabel) {
    const double W = 900, H = 580, top = 80, base = 480, left = 80, right = W - 40;
    std::ofstream f(filename);
    f << "<svg xmlns='http://www.w3.org/2000/svg' width='" << W << "' height='" << H
      << "' viewBox='0 0 " << W << " " << H << "'>\n";
    f << "<rect width='" << W << "' height='" << H << "' fill='white'/>\n";
    f << "<text x='" << W/2 << "' y='40' text-anchor='middle' font-family='sans-serif' "
         "font-size='20' font-weight='bold' fill='#2c2c2a'>" << esc(title) << "</text>\n";

    if (!data.empty()) {
        double mn = data[0], mx = data[0];
        for (double v : data) { mn = std::min(mn, v); mx = std::max(mx, v); }
        if (mx <= mn) mx = mn + 1;
        double bw = (mx - mn) / bins;
        std::vector<int> counts(bins, 0);
        for (double v : data) {
            int b = (int)((v - mn) / bw);
            if (b < 0) b = 0;
            if (b >= bins) b = bins - 1;
            counts[b]++;
        }
        int maxc = 1;
        for (int c : counts) maxc = std::max(maxc, c);
        double plotW = right - left, slot = plotW / bins;
        for (int i = 0; i < bins; ++i) {
            double h = (double)counts[i] / maxc * (base - top);
            double x = left + i * slot;
            f << "<rect x='" << fmt(x + 1,1) << "' y='" << fmt(base - h,1) << "' width='"
              << fmt(slot - 2,1) << "' height='" << fmt(h,1) << "' fill='#d85a30' opacity='0.85'/>\n";
        }
        f << "<line x1='" << left << "' y1='" << base << "' x2='" << right << "' y2='" << base
          << "' stroke='#888780' stroke-width='1'/>\n";
        f << "<text x='" << left << "' y='" << base + 22 << "' font-family='sans-serif' "
             "font-size='12' fill='#555550'>" << fmt(mn,0) << "</text>\n";
        f << "<text x='" << right << "' y='" << base + 22 << "' text-anchor='end' "
             "font-family='sans-serif' font-size='12' fill='#555550'>" << fmt(mx,0) << "</text>\n";
    }
    f << "<text x='" << (left + right)/2 << "' y='" << H - 14 << "' text-anchor='middle' "
         "font-family='sans-serif' font-size='13' fill='#555550'>" << esc(xLabel) << "</text>\n";
    f << "<text x='20' y='" << (top + base)/2 << "' font-family='sans-serif' font-size='13' "
         "fill='#555550' transform='rotate(-90 20 " << (top+base)/2 << ")' text-anchor='middle'>"
      << esc(yLabel) << "</text>\n";
    f << "</svg>\n";
}

}  // namespace svg
