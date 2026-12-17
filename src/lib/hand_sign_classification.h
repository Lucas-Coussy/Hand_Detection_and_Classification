#include "hand_keypoint_detection.h"
#include "get_data.h"
#include <iostream>
#include <array>
#include <string>
#include <vector>


struct Hand_metric {
    std::array<float, 16> distance;
    // 0 : distance wrist thumb tips
    // 1 : distance wrist index tips
    // 2 : distance wrist middle tips
    // 3 : distance wrist ring tips
    // 4 : distance wrist pinky tips
    // 5 : distance thumb tips index tips
    // 6 : distance thumb tips middle tips
    // 7 : distance thumb tips ring tips
    // 8 : distance thumb tips pinky tips
    // 9 : distance index tips middle tips
    // 10 : distance index tips ring tips
    // 11 : distance index tips pinky tips
    // 12 : distance middle tips ring tips
    // 13 : distance middle tips pinky tips
    // 14 : distance ring tips pinky tips
    // 15 : distance wriste root middle
};


class hand_sign_classification {
public:
    Hand_metric get_hand_metric(Hand& hand);
    Hand_metric toMetric(const Sample& s);
    float similarity(Hand_metric& vect_1, Hand_metric& vect_2, float threshold);
    std::string get_hand_sign(Hand& hand, float threshold, Data& data);
private:
};