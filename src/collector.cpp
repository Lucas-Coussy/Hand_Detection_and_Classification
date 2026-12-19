#include "lib/hand_keypoint_detection.h"
#include "lib/hand_sign_classification.h"
#include "lib/hand_metric.h"
#include "lib/hand_motion.h"
#include <opencv2/opencv.hpp>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace cv;
using namespace std;

// ---- config -----------------------------------------------------------
const vector<string> LABELS = {"punch","cut","flatten","index up", "major up", "thumb up", "pinky up", "fist", "flat hand", "flick major", "flick index",
     "kon", "korean heart", "domain expension", "perfect", "phone", "v_sign",};

// true : row = label, 16 distances (same as before), move
// false: row = label, 16 distances (old format, readCSV unchanged)
const bool WRITE_MOVE = true;
const int  MOTION_CACHE = 5;
// ------------------------------------------------------------------------

// usage: ./collector [dataset.csv]
// r = start/stop recording the current label
// n / p = next / previous label (stops recording)
// ESC = quit (everything already written is kept)
int main(int argc, char** argv) {
    const string path = argc > 1 ? argv[1] : "data/signs.csv";

    hand_keypoint_detection tracker("model/hand_detector.onnx", "model/hand_landmark_detector.onnx");
    hand_to_metric htm;
    hand_sign_classification hsc;
    hand_motion motion(MOTION_CACHE);

    ofstream out(path, ios::app);
    if (!out) { cerr << "Cannot open " << path << " for writing" << endl; return -1; }

    VideoCapture cap(0);
    if (!cap.isOpened()) { cerr << "Could not open the camera device" << endl; return -1; }
    cap.set(CAP_PROP_FRAME_WIDTH, 640);
    cap.set(CAP_PROP_FRAME_HEIGHT, 480);
    cap.set(CAP_PROP_BUFFERSIZE, 1);

    size_t li = 0;
    bool recording = false;
    int total = 0;
    vector<int> counts(LABELS.size(), 0);

    Mat frame;
    while (cap.read(frame)) {
        flip(frame, frame, 1);
        const double t = (double)getTickCount() / getTickFrequency();
        vector<Hand> hands = tracker.process(frame);

        for (size_t i = 0; i < hands.size(); i++) {
            for (const auto& pr : POSE_PAIRS)
                line(frame, hands[i].pts[pr[0]], hands[i].pts[pr[1]], Scalar(0, 255, 255), 2);
            for (const auto& p : hands[i].pts)
                circle(frame, p, 4, Scalar(0, 0, 255), -1);
        }

        const bool oneHand = (hands.size() == 1);
        Move mv = Move::NONE;
        if (oneHand) {
            motion.update(hands[0], t);
            mv = motion.classify();
        } else {
            motion.reset();
        }

        // one row per frame while recording
        if (recording && oneHand && motion.ready()) {
            Hand_metric hm = htm.get_hand_metric(hands[0]);
            out << LABELS[li];
            for (float v : hm.distance) out << ',' << v;
            if (WRITE_MOVE) {
                auto [dx, dy] = moveToVec(mv);
                out << ',' << dx << ',' << dy;
            }
            out << '\n';
            counts[li]++;
            total++;
        }

        // ---- overlay ----
        const Scalar col = recording ? Scalar(0, 0, 255) : Scalar(0, 255, 0);
        putText(frame, "Show: " + LABELS[li], Point(10, 40), FONT_HERSHEY_SIMPLEX, 1.2, col, 3);
        putText(frame, format("%s  label n=%d  total=%d", recording ? "REC" : "idle", counts[li], total),
                Point(10, 75), FONT_HERSHEY_SIMPLEX, 0.7, col, 2);
        putText(frame, "move: " + moveToString(mv), Point(10, 105), FONT_HERSHEY_SIMPLEX, 0.7, col, 2);
        if (!oneHand)
            putText(frame, hands.empty() ? "waiting for a hand..." : "show ONE hand only",
                    Point(10, 450), FONT_HERSHEY_SIMPLEX, 0.8, Scalar(0, 0, 255), 2);
        if (recording)
            rectangle(frame, Point(0, 0), Point(frame.cols - 1, frame.rows - 1), Scalar(0, 0, 255), 6);

        imshow("Collector", frame);

        const int k = waitKey(1) & 0xFF;   // mask: on Linux/GTK waitKey can return extra high bits
        if (k == 27) break;
        if (k == 'r') {
            recording = !recording;
            if (!recording) out.flush();
        }
        if (k == 'n' || k == 'p') {
            recording = false;
            out.flush();
            li = (k == 'n') ? (li + 1) % LABELS.size() : (li + LABELS.size() - 1) % LABELS.size();
        }
    }

    out.flush();
    cout << total << " samples written to " << path << endl;
    return 0;
}