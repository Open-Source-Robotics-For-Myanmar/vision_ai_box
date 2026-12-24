#include "OnnxDevice.hpp"
#include <iostream>
#include <stdexcept>

int main()
{
    try {
        Ort::SessionOptions cpu;
        configure_onnx_device(cpu, "cpu", 0, 2);
        validate_onnx_device("cuda", 0);
        for (const auto& provider : {"CPU", "tensorrt", ""}) {
            bool rejected = false;
            try { validate_onnx_device(provider, 0); }
            catch (const std::invalid_argument&) { rejected = true; }
            if (!rejected) throw std::runtime_error("invalid provider accepted");
        }
        for (int id : {-1, 32}) {
            bool rejected = false;
            try { validate_onnx_device("cuda", id); }
            catch (const std::invalid_argument&) { rejected = true; }
            if (!rejected) throw std::runtime_error("invalid CUDA device accepted");
        }
        const auto providers = Ort::GetAvailableProviders();
        if (std::find(providers.begin(), providers.end(), "CUDAExecutionProvider") == providers.end()) {
            bool rejected = false;
            try {
                Ort::SessionOptions cuda;
                configure_onnx_device(cuda, "cuda", 0, 2);
            } catch (const std::runtime_error&) { rejected = true; }
            if (!rejected) throw std::runtime_error("CUDA request silently accepted by CPU-only runtime");
        }
        std::cout << "ONNX device configuration tests passed\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
