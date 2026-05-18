cmake_minimum_required(VERSION 3.10)
project(PiQME VERSION 1.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# -----------------------------------------------------------------------------
# Dependency: LZ4 & Zstd
# -----------------------------------------------------------------------------
find_path(LZ4_INCLUDE_DIR lz4.h)
find_library(LZ4_LIBRARY lz4)
find_path(ZSTD_INCLUDE_DIR zstd.h)
find_library(ZSTD_LIBRARY zstd)

if(NOT LZ4_INCLUDE_DIR OR NOT LZ4_LIBRARY)
    message(FATAL_ERROR "LZ4 library not found. Please install it (e.g., brew install lz4 or apt-get install liblz4-dev)")
endif()

if(ZSTD_INCLUDE_DIR AND ZSTD_LIBRARY)
    add_definitions(-DUSE_ZSTD)
    include_directories(${ZSTD_INCLUDE_DIR})
    message(STATUS "[+] Zstandard found: Enabling high-efficiency compression")
else()
    message(WARNING "[-] Zstandard not found: Falling back to LZ4 only")
endif()

include_directories(${LZ4_INCLUDE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}/metal-cpp)

# -----------------------------------------------------------------------------
# Core Sources
# -----------------------------------------------------------------------------
set(SOURCES 
    src/main.cpp 
    src/cpu_backend.cpp
)

set(BACKEND_LIBS "")

# -----------------------------------------------------------------------------
# Backend Detection: Apple Metal
# -----------------------------------------------------------------------------
if(APPLE)
    message(STATUS "[+] Apple System Detected: Enabling Metal Backend")
    add_definitions(-DUSE_METAL)
    
    find_library(METAL_FRAMEWORK Metal REQUIRED)
    find_library(FOUNDATION_FRAMEWORK Foundation REQUIRED)
    find_library(QUARTZCORE_FRAMEWORK QuartzCore REQUIRED)
    
    list(APPEND BACKEND_LIBS ${METAL_FRAMEWORK} ${FOUNDATION_FRAMEWORK} ${QUARTZCORE_FRAMEWORK})
    list(APPEND SOURCES src/metal_backend.cpp src/metal_impl.cpp)

    # Compile Metal Kernel (Apple Only)
    set(KERNEL_SRC ${CMAKE_CURRENT_SOURCE_DIR}/src/kernel.metal)
    set(KERNEL_AIR ${CMAKE_CURRENT_BINARY_DIR}/kernel.air)
    set(KERNEL_LIB ${CMAKE_CURRENT_BINARY_DIR}/kernel.metallib)

    add_custom_command(
        OUTPUT ${KERNEL_LIB}
        COMMAND xcrun -sdk macosx metal -I${CMAKE_CURRENT_SOURCE_DIR}/include -c ${KERNEL_SRC} -o ${KERNEL_AIR}
        COMMAND xcrun -sdk macosx metallib ${KERNEL_AIR} -o ${KERNEL_LIB}
        DEPENDS ${KERNEL_SRC}
        COMMENT "Compiling Apple Metal GPU kernels..."
    )
    list(APPEND SOURCES ${KERNEL_LIB}) # Ensure it's part of the build graph
else()
    message(STATUS "[+] Non-Apple System Detected: Metal backend disabled")
endif()

# -----------------------------------------------------------------------------
# Backend Detection: OpenCL (Linux/Generic GPU)
# -----------------------------------------------------------------------------
find_package(OpenCL)
if(OpenCL_FOUND)
    message(STATUS "[+] OpenCL Found: Enabling GPU Acceleration (AMD/NVIDIA/Intel)")
    add_definitions(-DUSE_OPENCL)
    include_directories(${OpenCL_INCLUDE_DIRS})
    list(APPEND SOURCES src/opencl_backend.cpp)
    list(APPEND BACKEND_LIBS ${OpenCL_LIBRARIES})
else()
    message(STATUS "[-] OpenCL Not Found: Linux GPU acceleration will be unavailable")
endif()

# -----------------------------------------------------------------------------
# Executable Configuration
# -----------------------------------------------------------------------------
add_executable(piqme ${SOURCES})
target_link_libraries(piqme ${LZ4_LIBRARY} ${ZSTD_LIBRARY} ${BACKEND_LIBS})

# Ensure the metallib is copied/built correctly next to the binary
if(APPLE)
    add_custom_target(compile_metal_kernels ALL DEPENDS ${KERNEL_LIB})
    add_dependencies(piqme compile_metal_kernels)
endif()
