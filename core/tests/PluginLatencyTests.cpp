#include "PluginManager.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>

extern "C" bool slow_inference_started();
using namespace std::chrono_literals;
void check(bool value, const char* message) { if (!value) throw std::runtime_error(message); }
int main(int argc, char** argv) {
    try {
        check(argc == 2, "test plugin directory required");
        Logger logger;
        PluginManager manager(logger);
        manager.discover_plugins(argv[1]);
        check(manager.select_plugin("slow_test_plugin"), "select slow detector");
        FrameContext frame{1, std::make_shared<cv::Mat>(32, 32, CV_8UC3, cv::Scalar(10, 20, 30)), {}};
        frame.captured_at = std::chrono::steady_clock::now();
        manager.process_frame(frame);
        const auto deadline = std::chrono::steady_clock::now() + 2s;
        while (!slow_inference_started() && std::chrono::steady_clock::now() < deadline)
            std::this_thread::sleep_for(1ms);
        check(slow_inference_started(), "inference must start");
        const auto before = std::chrono::steady_clock::now();
        const auto info = manager.get_all_plugin_info();
        check(std::chrono::steady_clock::now() - before < 100ms, "dashboard must not wait for 300 ms inference");
        check(info[0]["settings"]["ready"] == true, "cached model status remains available");
        for (int i = 2; i <= 3; ++i) {
            auto next = frame;
            next.sequence = i;
            next.captured_at = std::chrono::steady_clock::now();
            manager.process_frame(next);
        }
        PluginResult result;
        std::shared_ptr<cv::Mat> source;
        while ((!manager.latest_seek_frame(result, source) || result.sequence != 3) &&
               std::chrono::steady_clock::now() < deadline) std::this_thread::sleep_for(2ms);
        check(result.sequence == 3, "latest frame replaces queued older frame");
        check(source == frame.color, "seek snapshot is paired to the inference source");
        check(result.inference_ms >= 290 && result.latency_ms >= result.inference_ms,
              "latency includes inference and queue wait");
        check(manager.unload_plugin("slow_test_plugin"), "unload detector");
        check(!manager.latest_seek_frame(result, source), "unload clears seek snapshot");
        std::cout << "Plugin latency tests passed\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
