#include "hand_keypoint_detection.h"
#include "hand_metric.h"
#include <string>
#include <fstream>
#include <cmath>

Hand_metric hand_to_metric::get_hand_metric(Hand& hand) {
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

Hand_metric hand_to_metric::toMetric(const Sample& s) {
    Hand_metric m;
    for (int i = 0; i < 15; i++) m.distance[i] = (float)s(i);
    m.distance[15] = 1.0f;
    return m;
}
