#include "lib/hand_keypoint_detection.h"
#include "lib/hand_sign_classification.h"
#include <opencv2/opencv.hpp>
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace cv;
using namespace std;
using Clock = chrono::steady_clock;

// ---- config -----------------------------------------------------------
// const vector<string> LABELS = {"fist", "flat_hand", "v_sign", "thumbs up", "index up"};  // order of the session
const vector<string> LABELS = {"index up", "major up", "thumb up", "pinky up", "fist", "flat hand", "flick major", "flick index",
     "kon", "korean heart", "domain expension", "perfect", "phone", "v_sign",};  // order of the session

const int    SHOTS_PER_LABEL = 5;    // photos taken for each sign
const double PREP_S          = 8.0;  // countdown before the first photo of a sign
const double SHOT_DELAY_S    = 8.0;  // countdown between photos of the same sign
const double FLASH_S         = 0.15; // visual feedback when a photo is taken
// ------------------------------------------------------------------------

static double secondsUntil(Clock::time_point t) {
    return chrono::duration<double>(t - Clock::now()).count();
}

// usage: ./collector [dataset.csv]
// ESC = abort (what was already written is kept)
int main(int argc, char** argv) {
    const string path = argc > 1 ? argv[1] : "data/signs.csv";

    hand_keypoint_detection tracker("model/hand_detector.onnx", "model/hand_landmark_detector.onnx");
    hand_sign_classification hsc;

    ofstream out(path, ios::app);
    if (!out) { cerr << "Cannot open " << path << " for writing" << endl; return -1; }

    VideoCapture cap(0);
    if (!cap.isOpened()) { cerr << "Could not open the camera device" << endl; return -1; }
    cap.set(CAP_PROP_FRAME_WIDTH, 640);
    cap.set(CAP_PROP_FRAME_HEIGHT, 480);
    cap.set(CAP_PROP_BUFFERSIZE, 1);

    size_t li = 0;   // current label
    int    si = 0;   // current shot for this label
    int    total = 0;
    Clock::time_point deadline = Clock::now() + chrono::duration_cast<Clock::duration>(chrono::duration<double>(PREP_S));
    Clock::time_point flashUntil = Clock::now();

    Mat frame;
    while (li < LABELS.size() && cap.read(frame)) {
        flip(frame, frame, 1);
        vector<Hand> hands = tracker.process(frame);

        for (size_t i = 0; i < hands.size(); i++) {
            for (const auto& pr : POSE_PAIRS)
                line(frame, hands[i].pts[pr[0]], hands[i].pts[pr[1]], Scalar(0, 255, 255), 2);
            for (const auto& p : hands[i].pts)
                circle(frame, p, 4, Scalar(0, 0, 255), -1);
        }

        const double remaining = secondsUntil(deadline);
        const bool oneHand = (hands.size() == 1);

        if (remaining <= 0.0 && oneHand) {
            // the "photo"
            Hand_metric hm = hsc.get_hand_metric(hands[0]);
            out << LABELS[li];
            for (float v : hm.distance) out << ',' << v;
            out << '\n';
            out.flush();
            total++;
            flashUntil = Clock::now() + chrono::duration_cast<Clock::duration>(chrono::duration<double>(FLASH_S));

            if (++si >= SHOTS_PER_LABEL) {
                si = 0;
                li++;
                deadline = Clock::now() + chrono::duration_cast<Clock::duration>(chrono::duration<double>(PREP_S));
            } else {
                deadline = Clock::now() + chrono::duration_cast<Clock::duration>(chrono::duration<double>(SHOT_DELAY_S));
            }
            if (li >= LABELS.size()) break;
        }

        // ---- overlay ----
        putText(frame, "Show: " + LABELS[li], Point(10, 40), FONT_HERSHEY_SIMPLEX, 1.2, Scalar(0, 255, 0), 3);
        putText(frame, format("shot %d/%d  (total %d)", si + 1, SHOTS_PER_LABEL, total),
                Point(10, 75), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0, 255, 0), 2);

        if (remaining > 0.0) {
            putText(frame, format("%d", (int)ceil(remaining)), Point(300, 260),
                    FONT_HERSHEY_SIMPLEX, 4.0, Scalar(255, 255, 255), 8);
        } else if (!oneHand) {
            putText(frame, hands.empty() ? "waiting for a hand..." : "show ONE hand only",
                    Point(10, 450), FONT_HERSHEY_SIMPLEX, 0.8, Scalar(0, 0, 255), 2);
        }
        if (Clock::now() < flashUntil)
            rectangle(frame, Point(0, 0), Point(frame.cols - 1, frame.rows - 1), Scalar(255, 255, 255), 20);

        imshow("Collector", frame);
        if (waitKey(1) == 27) break;
    }

    cout << total << " samples written to " << path << endl;
    return 0;
}