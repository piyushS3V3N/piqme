#ifdef USE_METAL
#include "Metal/Metal.hpp"
#include "compute_backend.h"
#include <iostream>
#include <algorithm>

class MetalBackend : public ComputeBackend {
public:
    std::string get_name() const override { return "Apple Metal GPU (Fast)"; }

    bool initialize() override {
        device = MTL::CreateSystemDefaultDevice();
        if (!device) return false;

        NS::Error* error = nullptr;
        auto path = NS::String::string("./kernel.metallib", NS::UTF8StringEncoding);
        library = device->newLibrary(path, &error);
        if (!library) return false;

        auto func_name = NS::String::string("csidh_encrypt", NS::UTF8StringEncoding);
        auto func = library->newFunction(func_name);
        if (!func) return false;

        pipeline = device->newComputePipelineState(func, &error);
        if (!pipeline) return false;

        return true;
    }

    bool process(csidh_params& params, key_exchange_request& req, std::vector<uint8_t>& data) override {
        MTL::Buffer* bParams = device->newBuffer(&params, sizeof(csidh_params), MTL::StorageModeShared);
        MTL::Buffer* bReq = device->newBuffer(&req, sizeof(key_exchange_request), MTL::StorageModeShared);
        MTL::Buffer* bData = device->newBuffer(data.data(), data.size(), MTL::StorageModeShared);

        MTL::CommandQueue* queue = device->newCommandQueue();
        MTL::CommandBuffer* cmd = queue->commandBuffer();
        MTL::ComputeCommandEncoder* enc = cmd->computeCommandEncoder();
        enc->setComputePipelineState(pipeline);
        enc->setBuffer(bParams, 0, 0);
        enc->setBuffer(bReq, 0, 1);
        enc->setBuffer(bData, 0, 2);
        enc->dispatchThreads(MTL::Size(data.size(), 1, 1), MTL::Size(std::min((int)data.size(), 32), 1, 1));
        enc->endEncoding();
        cmd->commit();
        cmd->waitUntilCompleted();

        std::copy_n((uint8_t*)bData->contents(), data.size(), data.begin());

        bParams->release(); bReq->release(); bData->release();
        queue->release();
        return true;
    }

    ~MetalBackend() {
        if (pipeline) pipeline->release();
        if (library) library->release();
        if (device) device->release();
    }

private:
    MTL::Device* device = nullptr;
    MTL::Library* library = nullptr;
    MTL::ComputePipelineState* pipeline = nullptr;
};

std::unique_ptr<ComputeBackend> create_metal_backend() {
    return std::make_unique<MetalBackend>();
}
#endif
