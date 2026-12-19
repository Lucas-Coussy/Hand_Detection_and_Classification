#include "hand_keypoint_detection.h"
#include "hand_metric.h"
#include "hand_sign_classification.h"
#include "get_data.h"
#include <string>
#include <fstream>
#include <cmath>

using namespace std;

Vec_space hand_sign_classification::get_vec_space(Hand& hand, Move m) {
    Hand_metric hm = htm.get_hand_metric(hand);
    Vec_space v;
    for (int i = 0; i < N_DIST; i++) v.dist[i] = hm.distance[i] / hm.distance[15];
    auto [dx, dy] = moveToVec(m);
    v.dir = { (float)dx, (float)dy };
    return v;
}

Vec_space hand_sign_classification::toVecSpace(const Sample& s) {   // from a CSV row
    Vec_space v;
    for (int i = 0; i < N_DIST; i++) v.dist[i] = (float)s(i) / (float)s(15);
    v.dir = { (float)s(N_DIST), (float)s(N_DIST + 1) };
    return v;
}

float hand_sign_classification::similarity(Vec_space& a, Vec_space& b, float w_dir) {
    float d = 0.f;
    for (int i = 0; i < N_DIST; i++) { float e = a.dist[i] - b.dist[i]; d += e * e; }
    for (int i = 0; i < N_DIR;  i++) { float e = a.dir[i]  - b.dir[i];  d += w_dir * e * e; }
    return d;
}

std::string hand_sign_classification::get_hand_sign(Hand& hand, Move m, float threshold, Data& data) {
    Vec_space current = get_vec_space(hand, m);

    float best_score = std::numeric_limits<float>::max();
    std::string best_label = "unknown";

    for (size_t i = 0; i < data.y.size(); i++) {
        Vec_space ref = toVecSpace(data.X[i]);
        float score = similarity(current, ref, W_dir);
        if (score < best_score) {
            best_score = score;
            best_label = data.y[i];
        }
    }
    return (best_score < threshold) ? best_label : "unknown";
}

// get const vector in .h
// make a function to apply similarity between computed vector and stored ones and return best one within threshold (return none otherwise)
// could add an editor option where a certain hand sign get you to store certain hand sign 
// (for exemple you have the left hand to make a storing option sign and you make the actual sign you want to store with your right hand)