#pragma once

#include <opencv2/core.hpp>

#include <chrono>
#include <cstdint>
#include <memory>

struct FrameContext
{
    std::uint64_t sequence{0};
    std::shared_ptr<cv::Mat> color;
    std::shared_ptr<cv::Mat> depth;
    std::chrono::steady_clock::time_point captured_at{};
};
