#include "IPlugin.hpp"
#include "SeekView.hpp"
#include <opencv2/imgcodecs.hpp>
#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>
extern "C" IPlugin* create_plugin(Logger*);
extern "C" void destroy_plugin(IPlugin*);
int main(int argc, char** argv)
{
    if (argc != 4) {
        std::cerr << "Usage: yolo26_smoke model.onnx model.names.json image.jpg\n";
        return 2;
    }
    try {
        std::unique_ptr<IPlugin, decltype(&destroy_plugin)> plugin(create_plugin(nullptr), destroy_plugin);
        if (!plugin) throw std::runtime_error("Plugin creation failed");
        plugin->init({});
        plugin->update_settings({{"model_path", argv[1]}, {"labels_path", argv[2]}});
        auto status = plugin->get_settings();
        if (!status.at("ready").get<bool>()) throw std::runtime_error(status.at("last_error").get<std::string>());
        std::cerr << "Provider: " << status.at("provider").get<std::string>()
                  << ", device " << status.at("device_id").get<int>() << '\n';
        FrameContext frame;
        frame.sequence = 1;
        frame.color = std::make_shared<cv::Mat>(cv::imread(argv[3]));
        if (frame.color->empty()) throw std::runtime_error("Cannot read image");
        auto result = plugin->process(frame);
        status = plugin->get_settings();
        if (!status.at("ready").get<bool>()) throw std::runtime_error(status.at("last_error").get<std::string>());
        for (const auto& box : result.detections) {
            if (!std::isfinite(box.x) || !std::isfinite(box.y) ||
                !std::isfinite(box.width) || !std::isfinite(box.height) ||
                box.x < 0 || box.y < 0 || box.width <= 0 || box.height <= 0 ||
                box.x + box.width > 1.00001f || box.y + box.height > 1.00001f ||
                box.confidence < 0.25f || box.confidence > 1 || box.class_id < 0)
                throw std::runtime_error("Invalid normalized detection");
        }
        const auto crops = make_seek_crops(result, *frame.color);
        std::size_t targets = 0;
        for (const auto& detection : result.detections)
            if (detection.label == "face" || detection.label == "person" || detection.label == "human") ++targets;
        if (crops.size() != std::min<std::size_t>(6, targets))
            throw std::runtime_error("Seek crop count does not match detected targets");
        plugin->update_settings({{"show_labels", false}});
        const auto hidden_labels = plugin->process(frame);
        for (const auto& detection : hidden_labels.detections)
            if (detection.label.empty()) throw std::runtime_error("Semantic labels must survive display toggle");
        plugin->set_enabled(false);
        if (!plugin->process(frame).detections.empty()) throw std::runtime_error("Disabled plugin emitted detections");
        std::cout << nlohmann::json(result).dump(2) << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
