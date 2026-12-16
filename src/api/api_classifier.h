#pragma once
// Classifier used by the C API only: same scoring as hand_sign_classification::get_hand_sign,
// but the samples live in memory (loaded from a path given by the caller, or added one by one)
// instead of being read from "data/signs.csv" on every call.
#include "hand_sign_classification.h"
#include <string>
#include <vector>

class api_classifier {
public:
    struct Sample { std::string label; Hand_metric metric; };

    bool load_csv(const std::string& path, size_t* loaded = nullptr);   // appends; false if unreadable
    bool save_csv(const std::string& path) const;
    void add_sample(const std::string& label, const Hand_metric& metric) { samples_.push_back({label, metric}); }
    void clear() { samples_.clear(); }
    const std::vector<Sample>& samples() const { return samples_; }

    Hand_metric get_hand_metric(Hand& hand) { return hsc_.get_hand_metric(hand); }
    // best_score (optional) = smallest distance found, +inf if there is no sample.
    std::string classify(Hand& hand, float threshold, float* best_score = nullptr);

private:
    hand_sign_classification hsc_;   // reused for get_hand_metric / similarity
    std::vector<Sample> samples_;
};
