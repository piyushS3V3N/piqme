#ifdef USE_OPENCL
#ifdef __APPLE__
#include <OpenCL/cl.h>
#else
#include <CL/cl.h>
#endif
#include "compute_backend.h"
#include <iostream>
#include <fstream>
#include <sstream>

class OpenCLBackend : public ComputeBackend {
public:
    std::string get_name() const override { return "OpenCL GPU (AMD/NVIDIA)"; }

    bool initialize() override {
        cl_uint num_platforms;
        clGetPlatformIDs(0, NULL, &num_platforms);
        if (num_platforms == 0) return false;

        std::vector<cl_platform_id> platforms(num_platforms);
        clGetPlatformIDs(num_platforms, platforms.data(), NULL);

        cl_uint num_devices;
        clGetDeviceIDs(platforms[0], CL_DEVICE_TYPE_GPU, 0, NULL, &num_devices);
        if (num_devices == 0) return false;

        std::vector<cl_device_id> devices(num_devices);
        clGetDeviceIDs(platforms[0], CL_DEVICE_TYPE_GPU, num_devices, devices.data(), NULL);
        device = devices[0];

        context = clCreateContext(NULL, 1, &device, NULL, NULL, NULL);
        queue = clCreateCommandQueue(context, device, 0, NULL);

        // Load and compile kernel
        std::ifstream f("src/kernel.cl");
        std::stringstream ss;
        ss << f.rdbuf();
        std::string src = ss.str();
        const char* src_ptr = src.c_str();
        program = clCreateProgramWithSource(context, 1, &src_ptr, NULL, NULL);
        if (clBuildProgram(program, 1, &device, "-I ./include", NULL, NULL) != CL_SUCCESS) {
            char log[4096];
            clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG, 4096, log, NULL);
            std::cerr << "OpenCL Build Error: " << log << std::endl;
            return false;
        }

        kernel = clCreateKernel(program, "csidh_encrypt", NULL);
        return true;
    }

    bool process(csidh_params& params, key_exchange_request& req, std::vector<uint8_t>& data) override {
        cl_mem bParams = clCreateBuffer(context, CL_MEM_READ_ONLY | CL_MEM_COPY_HOST_PTR, sizeof(csidh_params), &params, NULL);
        cl_mem bReq = clCreateBuffer(context, CL_MEM_READ_WRITE | CL_MEM_COPY_HOST_PTR, sizeof(key_exchange_request), &req, NULL);
        cl_mem bData = clCreateBuffer(context, CL_MEM_READ_WRITE | CL_MEM_COPY_HOST_PTR, data.size(), data.data(), NULL);

        clSetKernelArg(kernel, 0, sizeof(cl_mem), &bParams);
        clSetKernelArg(kernel, 1, sizeof(cl_mem), &bReq);
        clSetKernelArg(kernel, 2, sizeof(cl_mem), &bData);

        size_t global_work_size = data.size();
        clEnqueueNDRangeKernel(queue, kernel, 1, NULL, &global_work_size, NULL, 0, NULL, NULL);
        clFinish(queue);

        clEnqueueReadBuffer(queue, bData, CL_TRUE, 0, data.size(), data.data(), 0, NULL, NULL);

        clReleaseMemObject(bParams); clReleaseMemObject(bReq); clReleaseMemObject(bData);
        return true;
    }

    ~OpenCLBackend() {
        if (kernel) clReleaseKernel(kernel);
        if (program) clReleaseProgram(program);
        if (queue) clReleaseCommandQueue(queue);
        if (context) clReleaseContext(context);
    }

private:
    cl_device_id device;
    cl_context context;
    cl_command_queue queue;
    cl_program program;
    cl_kernel kernel;
};

std::unique_ptr<ComputeBackend> create_opencl_backend() {
    return std::make_unique<OpenCLBackend>();
}
#endif
