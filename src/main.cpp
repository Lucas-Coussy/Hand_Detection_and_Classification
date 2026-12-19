#include "lib/hand_keypoint_detection.h"
#include "hand_motion.h" 
#include "lib/hand_sign_classification.h"
#include "lib/get_data.h"
#include <string>

using namespace cv;
using namespace std;

const Scalar lineColors[4] = {Scalar(0, 255, 255), Scalar(255, 255, 0)};

int main() {
    hand_keypoint_detection tracker("model/hand_detector.onnx", "model/hand_landmark_detector.onnx");
    // hand_keypoint_detection tracker("model/hand_detector.onnx", "model/handpose_estimation_mediapipe_2023feb.onnx");
    hand_motion motion(5);                           // before the while loop
    hand_sign_classification hsc;
    get_data gd;

    VideoCapture cap(0);
    if (!cap.isOpened()) { cerr << "Could not open the camera device" << endl; return -1; }
    cap.set(CAP_PROP_FRAME_WIDTH, 640);
    cap.set(CAP_PROP_FRAME_HEIGHT, 480);
    cap.set(CAP_PROP_BUFFERSIZE, 1);

    string shown;          // last accepted sign
    int showFrames = 0;    // how much longer to keep it on screen

    // Get frame width and height
    int frame_width = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_WIDTH));
    int frame_height = static_cast<int>(cap.get(cv::CAP_PROP_FRAME_HEIGHT));
 
    // Define the codec and create VideoWriter object
    VideoWriter out("data/output_2.avi", VideoWriter::fourcc('M','J','P','G'),
                30.0, Size(frame_width, frame_height));

    Data data = gd.readCSV("data/signs.csv");

    Mat frame;
    while (cap.read(frame)) {
        int64 t0 = getTickCount();
        flip(frame, frame, 1);
        vector<Hand> hands = tracker.process(frame);
        for (size_t i = 0; i < hands.size(); i++) {
                for (const auto& pr : POSE_PAIRS)
                    line(frame, hands[i].pts[pr[0]], hands[i].pts[pr[1]], lineColors[i], 2);
                for (const auto& p : hands[i].pts)
                    circle(frame, p, 4, Scalar(0, 0, 255), -1);
            }

        // float sim = 0.f;
        double t = (double)getTickCount() / getTickFrequency();
        Move mv = Move::NONE;
        std::string real_sign = "no sign";
        if (!hands.empty()) {
            motion.update(hands[0], t);
            mv = motion.classify();
            real_sign = hsc.get_hand_sign(hands[0], mv, 5.0f, data);
        } else {
            motion.reset();                              // otherwise the cache spans a gap
        }

        double fps = getTickFrequency() / (getTickCount() - t0);
        putText(frame, format("%.1f fps  hands: %d", fps, (int)hands.size()),
                Point(10, 30), FONT_HERSHEY_SIMPLEX, 0.7, Scalar(0, 255, 0), 2);
        putText(frame, "move: " + moveToString(mv), Point(10, 90),
                FONT_HERSHEY_SIMPLEX, 0.9, Scalar(0, 255, 0), 2);
        putText(frame, real_sign, Point(10, 60), FONT_HERSHEY_SIMPLEX, 0.9, Scalar(0, 255, 0), 2);
        
        out.write(frame);

        imshow("Hand", frame);
        if (waitKey(1) == 27) break;

        }

        out.release();
    }
