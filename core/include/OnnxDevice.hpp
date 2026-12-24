#pragma once

#include <onnxruntime_cxx_api.h>
#include <algorithm>
#include <cstdlib>
#include <stdexcept>
#include <string>

inline void validate_onnx_device(const std::string& provider, int device_id)
{
    if (provider != "cpu" && provider != "cuda")
        throw std::invalid_argument("execution_provider must be cpu or cuda");
    if (device_id < 0 || device_id > 31)
        throw std::invalid_argument("device_id must be from 0 to 31");
}

// CPU builds remain usable. Selecting CUDA is explicit: loading a CUDA session
// must succeed, otherwise the plugin reports an error instead of loading CPU.
inline void configure_onnx_device(Ort::SessionOptions& options,
                                  const std::string& provider, int device_id,
                                  int cpu_threads)
{
    validate_onnx_device(provider, device_id);
    if (const char* prefix = std::getenv("VISION_ORT_PROFILE_PREFIX"); prefix && *prefix)
        options.EnableProfiling(prefix);
    options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
    options.SetIntraOpNumThreads(cpu_threads);
    options.SetInterOpNumThreads(1);
    options.SetExecutionMode(ExecutionMode::ORT_SEQUENTIAL);
    options.AddConfigEntry("session.intra_op.allow_spinning", "0");
    if (provider == "cuda") {
        const auto available = Ort::GetAvailableProviders();
        if (std::find(available.begin(), available.end(), "CUDAExecutionProvider") == available.end())
            throw std::runtime_error("CUDAExecutionProvider unavailable: use ONNX Runtime GPU and CUDA/cuDNN libraries");
        OrtCUDAProviderOptionsV2* raw = nullptr;
        Ort::ThrowOnError(Ort::GetApi().CreateCUDAProviderOptions(&raw));
        struct ReleaseOptions {
            OrtCUDAProviderOptionsV2* value;
            ~ReleaseOptions() { Ort::GetApi().ReleaseCUDAProviderOptions(value); }
        } cleanup{raw};
        const std::string id = std::to_string(device_id);
        const char* keys[] = {"device_id", "cudnn_conv_algo_search", "do_copy_in_default_stream"};
        const char* values[] = {id.c_str(), "HEURISTIC", "1"};
        Ort::ThrowOnError(Ort::GetApi().UpdateCUDAProviderOptions(raw, keys, values, 3));
        options.AppendExecutionProvider_CUDA_V2(*raw);
    }
}
