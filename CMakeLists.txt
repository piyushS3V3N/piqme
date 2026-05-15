cmake_minimum_required(VERSION 3.10)
project(PiQME VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find LZ4
find_path(LZ4_INCLUDE_DIR lz4.h)
find_library(LZ4_LIBRARY lz4)

if(NOT LZ4_INCLUDE_DIR OR NOT LZ4_LIBRARY)
    message(FATAL_ERROR "LZ4 library not found. Please install it (e.g., brew install lz4 or apt-get install liblz4-dev)")
endif()

include_directories(${LZ4_INCLUDE_DIR} ./include ./metal-cpp)

set(SOURCES src/main.cpp src/cpu_backend.cpp)

# Hardware Detection
if(APPLE)
    message(STATUS "[+] Apple System Detected: Enabling Metal Backend")
    add_definitions(-DUSE_METAL)
    find_library(METAL_FRAMEWORK Metal REQUIRED)
    find_library(FOUNDATION_FRAMEWORK Foundation REQUIRED)
    find_library(QUARTZCORE_FRAMEWORK QuartzCore REQUIRED)
    set(BACKEND_LIBS ${METAL_FRAMEWORK} ${FOUNDATION_FRAMEWORK} ${QUARTZCORE_FRAMEWORK})
    list(APPEND SOURCES src/metal_backend.cpp src/metal_impl.cpp)
else()
    message(STATUS "[+] Linux/Other System Detected")
endif()

# Check for OpenCL
find_package(OpenCL)
if(OpenCL_FOUND)
    message(STATUS "[+] OpenCL Found: Enabling GPU Acceleration for Linux/AMD/NVIDIA")
    add_definitions(-DUSE_OPENCL)
    include_directories(${OpenCL_INCLUDE_DIRS})
    list(APPEND SOURCES src/opencl_backend.cpp)
    set(BACKEND_LIBS ${BACKEND_LIBS} ${OpenCL_LIBRARIES})
else()
    message(STATUS "[-] OpenCL Not Found: GPU Acceleration on Linux will be unavailable")
endif()

add_executable(piqme ${SOURCES})
target_link_libraries(piqme ${LZ4_LIBRARY} ${BACKEND_LIBS})

# Custom command to compile Metal kernel on macOS
if(APPLE)
    add_custom_command(TARGET piqme POST_BUILD
        COMMAND xcrun -sdk macosx metal -I${CMAKE_CURRENT_SOURCE_DIR}/include -c ${CMAKE_CURRENT_SOURCE_DIR}/src/kernel.metal -o ${CMAKE_CURRENT_BINARY_DIR}/kernel.air
        COMMAND xcrun -sdk macosx metallib ${CMAKE_CURRENT_BINARY_DIR}/kernel.air -o ${CMAKE_CURRENT_BINARY_DIR}/kernel.metallib
        COMMENT "Compiling Metal kernel..."
    )
endif()
