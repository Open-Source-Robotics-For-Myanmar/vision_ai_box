#include "IPlugin.hpp"
#include <atomic>
#include <chrono>
#include <thread>

namespace { std::atomic<bool> started{false}; }
extern "C" bool slow_inference_started() { return started.load(); }
class SlowPlugin final : public IPlugin {
    bool enabled_ = true;
public:
    std::string get_name() const override { return "slow_test_plugin"; }
    void init(const nlohmann::json&) override {}
    void update_settings(const nlohmann::json&) override {}
    nlohmann::json get_settings() const override { return {{"ready", true}, {"enabled", enabled_}}; }
    void set_enabled(bool value) override { enabled_ = value; }
    bool is_enabled() const override { return enabled_; }
    PluginResult process(const FrameContext&) override {
        started = true;
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        return {};
    }
};
extern "C" IPlugin* create_plugin(Logger*) { return new SlowPlugin; }
extern "C" void destroy_plugin(IPlugin* plugin) { delete plugin; }
