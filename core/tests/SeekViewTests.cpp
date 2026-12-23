#include "SeekView.hpp"
#include <iostream>
#include <limits>
#include <stdexcept>

void check(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
int main() {
    try {
        cv::Mat source(600, 800, CV_8UC3, cv::Scalar(20, 40, 180));
        PluginResult result;
        result.plugin = "face_detection";
        result.detections = {{.9f, .9f, .2f, .2f, .8f, 0, "face"}};
        auto crops = make_seek_crops(result, source);
        check(crops.size() == 1, "face at edge must be cropped safely");
        auto image = cv::imdecode(crops[0].jpeg, cv::IMREAD_COLOR);
        check(!image.empty() && image.cols <= 320 && image.rows <= 320, "bounded JPEG crop");
        check(cv::norm(image.at<cv::Vec3b>(0, 0), cv::Vec3b(20, 40, 180)) < 8, "crop contains source pixels");
        result.plugin = "object_detection";
        check(make_seek_crops(result, source).empty(), "YOLO face is not a human target");
        result.detections = {{0, 0, .5f, 1, .9f, 7, "person"}, {0, 0, 1, 1, .99f, 0, "car"}};
        crops = make_seek_crops(result, source);
        check(crops.size() == 1 && crops[0].detection.label == "person", "semantic person label independent of class index");
        result.detections.assign(20, {0, 0, 1, 1, .5f, 0, "human"});
        result.detections.back().confidence = .99f;
        crops = make_seek_crops(result, source);
        check(crops.size() == 6 && crops.front().detection.confidence == .99f, "bounded crops sorted by score");
        result.detections = {{std::numeric_limits<float>::quiet_NaN(), 0, 1, 1, 1, 0, "person"},
                             {0, 0, -1, 1, 1, 0, "person"}, {2, 2, 1, 1, 1, 0, "person"}};
        check(make_seek_crops(result, source).empty(), "invalid boxes ignored");
        check(make_seek_crops(result, {}).empty(), "empty source ignored");
        result.detections = {{0, 0, 1, 1, 1, 0, "person"}};
        check(make_seek_crops(result, cv::Mat(4000, 1, CV_8UC3, cv::Scalar(1, 2, 3))).size() == 1, "thin crops resize safely");
        std::cout << "Seek view tests passed\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
