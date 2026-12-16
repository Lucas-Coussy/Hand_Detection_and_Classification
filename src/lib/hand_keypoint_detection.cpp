#include "hand_keypoint_detection.h"
#include <cmath>

using namespace std;
using namespace cv;

static vector<Point2f> makeAnchors(int inh) {
    vector<Point2f> anchors;
    const int grids[]   = {inh / 8, inh / 16, inh / 32};
    const int repeats[] = {2, 2, 6};
    for (int l = 0; l < 3; l++)
        for (int y = 0; y < grids[l]; y++)
            for (int x = 0; x < grids[l]; x++)
                for (int r = 0; r < repeats[l]; r++)
                    anchors.emplace_back((x + 0.5f) / grids[l], (y + 0.5f) / grids[l]);
    return anchors;
}

static Rect palmToRoi(const Rect& palm) {
    float cx = palm.x + palm.width * 0.5f;
    float cy = palm.y + palm.height * 0.5f - 0.5f * palm.height;
    float s  = max(palm.width, palm.height) * 2.6f;
    return Rect(int(cx - s / 2), int(cy - s / 2), int(s), int(s));
}

hand_keypoint_detection::hand_keypoint_detection(const string& detectorPath, const string& landmarkPath)
    : netDet_(dnn::readNetFromONNX(detectorPath)),
      netLm_(dnn::readNetFromONNX(landmarkPath)),
      anchors_(makeAnchors(IN_DET))
{
    for (dnn::Net* n : {&netDet_, &netLm_}) {
        n->setPreferableBackend(dnn::DNN_BACKEND_OPENCV);
        n->setPreferableTarget(dnn::DNN_TARGET_CPU);
    }
    outDet_ = netDet_.getUnconnectedOutLayersNames();
    outLm_  = netLm_.getUnconnectedOutLayersNames();
}

vector<Rect> hand_keypoint_detection::detectHands(const Mat& frame) {
    int side = max(frame.cols, frame.rows);
    int padX = (side - frame.cols) / 2, padY = (side - frame.rows) / 2;
    Mat sq;
    copyMakeBorder(frame, sq, padY, side - frame.rows - padY,
                   padX, side - frame.cols - padX, BORDER_CONSTANT, Scalar(0, 0, 0));

    Mat blob = dnn::blobFromImage(sq, 1.0 / 127.5, Size(IN_DET, IN_DET),
                                  Scalar(127.5, 127.5, 127.5), true, false);
    netDet_.setInput(blob);
    vector<Mat> outs;
    netDet_.forward(outs, outDet_);

    const Mat *boxes = nullptr, *scores = nullptr;
    for (const Mat& o : outs) {
        if (o.total() == anchors_.size() * 18) boxes = &o;
        else if (o.total() == anchors_.size()) scores = &o;
    }
    if (!boxes || !scores) return {};

    const float* b = boxes->ptr<float>();
    const float* s = scores->ptr<float>();

    vector<Rect> palms;
    vector<float> probs;
    for (size_t i = 0; i < anchors_.size(); i++) {
        float p = 1.f / (1.f + exp(-s[i]));
        if (p < SCORE_THR) continue;
        const float* d = b + i * 18;
        float cx = (anchors_[i].x + d[0] / IN_DET) * side - padX;
        float cy = (anchors_[i].y + d[1] / IN_DET) * side - padY;
        float w  = d[2] / IN_DET * side;
        float h  = d[3] / IN_DET * side;
        palms.emplace_back(int(cx - w / 2), int(cy - h / 2), int(w), int(h));
        probs.push_back(p);
    }

    vector<int> keep;
    dnn::NMSBoxes(palms, probs, SCORE_THR, NMS_THR, keep);

    vector<Rect> rois;
    for (int idx : keep) {
        rois.push_back(palmToRoi(palms[idx]));
        if ((int)rois.size() == MAX_HANDS) break;
    }
    return rois;
}

bool hand_keypoint_detection::detectLandmarks(const Mat& frame, const Rect& roi, Hand& out) {
    double sc = double(IN_LM) / roi.width;
    Mat M = (Mat_<double>(2, 3) << sc, 0, -roi.x * sc, 0, sc, -roi.y * sc);
    Mat crop;
    warpAffine(frame, crop, M, Size(IN_LM, IN_LM));

    Mat blob = dnn::blobFromImage(crop, 1.0 / 255, Size(IN_LM, IN_LM), Scalar(), true, false);
    netLm_.setInput(blob);
    vector<Mat> outs;
    netLm_.forward(outs, outLm_);

    // the landmark model's outputs are [landmarks, conf, handedness, world_landmarks]
    if (outs.size() < 2 || outs[0].total() != 1) return false;
    float conf = outs[0].ptr<float>()[0];
    if (conf < SCORE_THR) return false;

    const Mat* lm = nullptr;
    double best = -1;
    for (const Mat& o : outs) {
        if (o.total() != 63) continue;
        double mn, mx;
        minMaxIdx(o.reshape(1, 1), &mn, &mx);
        double a = max(abs(mn), abs(mx));
        if (a > best) { best = a; lm = &o; }
    }
    if (!lm) return false;

    const float* d = lm->ptr<float>();
    float k = (best <= 2.0) ? (float)IN_LM : 1.f;
    for (int i = 0; i < 21; i++) {
        out.pts[i].x = roi.x + d[3*i]     * k * roi.width / IN_LM;
        out.pts[i].y = roi.y + d[3*i + 1] * k * roi.width / IN_LM;
    }
    out.roi = roi;
    out.score = conf;
    return true;
}

// const float hand_keypoint_detection::CONF_THR = 0.8f;

static Rect roiFromLandmarks(const Hand& h, float scale) {
    Point2f wrist  = h.pts[0];
    Point2f middle = h.pts[9];
    float palm = (float)norm(middle - wrist);
    float s = palm * scale;
    return Rect(int(middle.x - s / 2), int(middle.y - s / 2), int(s), int(s));
}

// intersection over the smaller box, not IoU (see note below)
static float overlap(const Rect& a, const Rect& b) {
    float inter = (float)(a & b).area();
    return inter / (min(a.area(), b.area()) + 1e-6f);
}

void hand_keypoint_detection::smooth(vector<Hand>& hands, float dt) {
    vector<bool> used(tracks_.size(), false);

    for (Hand& h : hands) {
        // Match to the nearest unused track by wrist position.
        int best = -1;
        float bestD = float(h.roi.width);          // max match distance ~ one hand size
        for (size_t t = 0; t < tracks_.size(); t++) {
            if (used[t]) continue;
            float d = float(norm(h.pts[0] - tracks_[t].wrist));
            if (d < bestD) { bestD = d; best = int(t); }
        }
        if (best < 0) {                            // new hand
            Track tr;
            for (auto& f : tr.f) { f.minCutoff = minCutoff; f.beta = beta; }
            tracks_.push_back(tr);
            used.push_back(true);
            best = int(tracks_.size()) - 1;
        }
        used[best] = true;

        Track& tr = tracks_[best];
        tr.missed = 0;
        for (int i = 0; i < 21; i++) {
            h.pts[i].x = tr.f[2 * i](h.pts[i].x, dt);
            h.pts[i].y = tr.f[2 * i + 1](h.pts[i].y, dt);
        }
        tr.wrist = h.pts[0];
    }

    // Age out tracks that weren't matched this frame.
    for (size_t t = tracks_.size(); t-- > 0; ) {
        if (t < used.size() && used[t]) continue;
        if (++tracks_[t].missed > MAX_MISSED) tracks_.erase(tracks_.begin() + t);
    }
}

vector<Hand> hand_keypoint_detection::process(const Mat& frame) {
    vector<Hand> hands;
    for (const Rect& roi : detectHands(frame)) {
        Hand h;
        if (detectLandmarks(frame, roi, h)) hands.push_back(h);
    }

    auto now = chrono::steady_clock::now();
    float dt = haveT_ ? chrono::duration<float>(now - lastT_).count() : 1.f / 30.f;
    dt = std::clamp(dt, 1e-3f, 0.5f);
    lastT_ = now; haveT_ = true;

    smooth(hands, dt);
    return hands;
}