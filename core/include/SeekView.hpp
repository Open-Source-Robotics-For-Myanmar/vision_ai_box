#pragma once

#include "PluginResult.hpp"
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

// Crop only the source frame paired with this result, never the current preview.
// Work is bounded and done by the HTTP worker, outside capture/inference locks.
struct SeekCrop {
    Detection detection;
    std::vector<unsigned char> jpeg;
};

inline std::vector<SeekCrop> make_seek_crops(const PluginResult& result, const cv::Mat& source)
{
    if (source.empty()) return {};
    std::vector<Detection> targets;
    for (const auto& d : result.detections) {
        const bool target = (result.plugin == "face_detection" && d.label == "face") ||
            (result.plugin == "object_detection" && (d.label == "person" || d.label == "human"));
        if (target && std::isfinite(d.x) && std::isfinite(d.y) &&
            std::isfinite(d.width) && std::isfinite(d.height) &&
            std::isfinite(d.confidence) && d.width > 0 && d.height > 0) targets.push_back(d);
    }
    std::stable_sort(targets.begin(), targets.end(), [](const auto& a, const auto& b) {
        return a.confidence > b.confidence;
    });
    std::vector<SeekCrop> crops;
    for (const auto& d : targets) {
        // Ten percent context around each box; clamp before converting to pixels.
        const int x1 = int(std::floor(std::clamp(double(d.x) - d.width * .1, 0., 1.) * source.cols));
        const int y1 = int(std::floor(std::clamp(double(d.y) - d.height * .1, 0., 1.) * source.rows));
        const int x2 = int(std::ceil(std::clamp(double(d.x) + d.width * 1.1, 0., 1.) * source.cols));
        const int y2 = int(std::ceil(std::clamp(double(d.y) + d.height * 1.1, 0., 1.) * source.rows));
        if (x2 <= x1 || y2 <= y1) continue;
        cv::Mat image = source(cv::Rect(x1, y1, x2 - x1, y2 - y1));
        const double scale = 320. / std::max(image.cols, image.rows);
        if (scale < 1.) cv::resize(image, image,
            {std::max(1, int(std::lround(image.cols * scale))),
             std::max(1, int(std::lround(image.rows * scale)))}, 0, 0, cv::INTER_AREA);
        SeekCrop crop{d, {}};
        if (cv::imencode(".jpg", image, crop.jpeg, {cv::IMWRITE_JPEG_QUALITY, 80}))
            crops.push_back(std::move(crop));
        if (crops.size() == 6) break;
    }
    return crops;
}
