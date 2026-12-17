#include "hand_keypoint_detection.h"
#include "hand_sign_classification.h"
#include "get_data.h"
#include <string>
#include <fstream>
#include <cmath>

Hand_metric hand_sign_classification::get_hand_metric(Hand& hand) {
    static const int pairs[16][2] = {
        {0,4},{0,8},{0,12},{0,16},{0,20},
        {4,8},{4,12},{4,16},{4,20},
        {8,12},{8,16},{8,20},
        {12,16},{12,20},
        {16,20},
        {0,9} // normalization value
    };
    Hand_metric hm;
    for (int i = 0; i < 16; i++) {
        hm.distance[i] = (float)cv::norm(hand.pts[pairs[i][0]] - hand.pts[pairs[i][1]]);
    }
    return hm;
}

Hand_metric hand_sign_classification::toMetric(const Sample& s) {
    Hand_metric m;
    for (int i = 0; i < 15; i++) m.distance[i] = (float)s(i);
    m.distance[15] = 1.0f;
    return m;
}

float hand_sign_classification::similarity(Hand_metric& vect_1, Hand_metric& vect_2, float threshold) {
    float dist = 0;
    for (size_t i = 0; i < vect_1.distance.size() - 1; i++) {
        dist +=  ((vect_1.distance[i]/vect_1.distance[15]) - (vect_2.distance[i]/vect_2.distance[15]))*((vect_1.distance[i]/vect_1.distance[15]) - (vect_2.distance[i]/vect_2.distance[15]));
    }
    return dist;
}

std::string hand_sign_classification::get_hand_sign(Hand& hand, float threshold, Data& data) {
    Hand_metric current = get_hand_metric(hand);

    float best_score = std::numeric_limits<float>::max();
    std::string best_label = "unknown";

    std::string line;
    for (int i = 0; i < data.y.size(); i++) {
        Hand_metric hand_ref = toMetric(data.X[i]);

        float score = similarity(current, hand_ref, threshold);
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