#pragma once

#include "IPlugin.hpp"
#include "FrameQueue.hpp"
#include "FramePreprocessor.hpp"
#include <atomic>
#include "Logger.hpp"
#include "PluginState.hpp"

#include <filesystem>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <thread>
#include <vector>

struct PluginInstance {
    mutable std::mutex call_mutex;
    void* handle{nullptr};
    IPlugin* plugin{nullptr};
    DestroyPluginFn destroy_fn{nullptr};
    PluginState state{PluginState::Loaded};
    // Protected by the manager registry mutex; readers never wait for inference.
    nlohmann::json settings = nlohmann::json::object();
    std::uint64_t settings_revision{0};
    ~PluginInstance();
    PluginInstance() = default;
    PluginInstance(const PluginInstance&) = delete;
    PluginInstance& operator=(const PluginInstance&) = delete;
};

class PluginManager {
public:
    explicit PluginManager(Logger& logger);
    ~PluginManager();

    bool load_plugin(const std::filesystem::path& plugin_path);
    bool load_plugin_by_name(const std::string& plugin_name);
    bool unload_plugin(const std::string& plugin_name);
    bool unload_all_plugins();
    void discover_plugins(const std::filesystem::path& plugins_directory);
    void scan_plugins();

    void process_frame(const FrameContext& frame);
    void stop_accepting_frames();
    nlohmann::json pipeline_info() const;
    void update_pipeline_settings(const nlohmann::json& settings);
    bool latest_result(PluginResult& result) const;
    bool latest_seek_frame(PluginResult& result, std::shared_ptr<cv::Mat>& source) const;
    void update_plugin_settings(const std::string& name, const nlohmann::json& config);
    nlohmann::json get_all_plugin_info() const;
    bool set_plugin_enabled(const std::string& name, bool enabled);
    bool select_plugin(const std::string& name);

private:
    void processing_loop();
    void process_frame_now(const FrameContext& frame);
    void clear_result();
    bool load_plugin_unlocked(const std::filesystem::path& plugin_path);
    bool unload_plugin_unlocked(const std::string& plugin_name);
    bool activate_plugin_unlocked(const std::string& name);
    std::vector<std::string> loaded_plugin_names_except(const std::string& keep_name) const;

    Logger& logger_;
    mutable std::mutex mutex_;
    std::mutex lifecycle_mutex_;
    std::unordered_map<std::string, std::shared_ptr<PluginInstance>> plugins_;
    std::unordered_map<std::string, std::filesystem::path> plugin_paths_;
    std::string active_plugin_name_;
    std::string loading_plugin_name_;
    std::filesystem::path plugin_directory_;
    // Capacity one: the detector should always get the freshest frame
    // available rather than one that was already stale before inference began.
    FrameQueue frame_queue_{1};
    mutable std::mutex pipeline_mutex_;
    PipelineSettings pipeline_settings_;
    std::atomic<std::uint64_t> queue_drops_{0};
    std::atomic<std::uint64_t> processing_errors_{0};
    std::thread processing_thread_;

    mutable std::mutex result_mutex_;
    PluginResult latest_result_;
    std::shared_ptr<cv::Mat> result_source_;
    std::chrono::steady_clock::time_point result_published_at_{};
    bool has_result_{false};
};