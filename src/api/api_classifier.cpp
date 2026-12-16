#include "api_classifier.h"
#include <fstream>
#include <limits>
#include <sstream>

bool api_classifier::load_csv(const std::string& path, size_t* loaded) {
    std::ifstream file(path);
    if (loaded) *loaded = 0;
    if (!file.is_open()) return false;

    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        std::vector<std::string> row;
        std::stringstream ss(line);
        std::string cell;
        while (std::getline(ss, cell, ',')) row.push_back(cell);

        if (row.size() != 17) continue;   // label + 16 values (also skips a malformed row)

        Hand_metric ref;
        try {
            for (int i = 0; i < 16; i++) ref.distance[i] = std::stof(row[i + 1]);
        } catch (const std::exception&) {
            continue;                      // header row or bad number
        }
        samples_.push_back({row[0], ref});
        if (loaded) ++*loaded;
    }
    return true;
}

bool api_classifier::save_csv(const std::string& path) const {
    std::ofstream out(path, std::ios::trunc);
    if (!out) return false;
    out.precision(std::numeric_limits<float>::max_digits10);
    for (const Sample& s : samples_) {
        out << s.label;
        for (float v : s.metric.distance) out << ',' << v;
        out << '\n';
    }
    out.flush();
    return bool(out);
}

// Same loop as get_hand_sign, the rows just come from memory instead of the file.
std::string api_classifier::classify(Hand& hand, float threshold, float* best_out) {
    Hand_metric current = hsc_.get_hand_metric(hand);

    float best_score = std::numeric_limits<float>::max();
    std::string best_label = "unknown";
    bool any = false;

    for (const Sample& s : samples_) {
        Hand_metric ref = s.metric;
        float score = hsc_.similarity(current, ref, threshold);
        if (score < best_score) {
            best_score = score;
            best_label = s.label;
            any = true;
        }
    }

    if (best_out) *best_out = any ? best_score : std::numeric_limits<float>::infinity();
    return (best_score < threshold) ? best_label : "unknown";
}
