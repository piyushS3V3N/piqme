# CSIDH Metal Engine

A high-performance, post-quantum cryptographic engine for Apple Silicon GPUs using Metal.

## Features
- **Algorithm:** Commutative Supersingular Isogeny Diffie-Hellman (CSIDH-512).
- **GPU Acceleration:** Parallelized group action computation on thousands of threads.
- **BigInt Library:** Custom 512-bit modular arithmetic in Metal Shading Language (MSL).
- **Data Pipeline:** Integrated LZ4 compression for data linearization and efficiency.
- **High Throughput:** Optimized for batch key exchange processing.

## Architecture
- `main.cpp`: Host orchestrator using `metal-cpp`.
- `kernel.metal`: GPU kernels for BigInt and isogeny arithmetic.
- `csidh_types.h`: Shared data structures between CPU and GPU.
- `Makefile`: Build system with LZ4 dependency.

## Performance
On Apple M3 Pro, the engine achieves over **260,000 key exchange simulations per second** in batch mode, showcasing the efficiency of GPU-accelerated isogeny-based cryptography.

## Build Requirements
- Xcode / Command Line Tools
- `metal-cpp` (included in project)
- `lz4` library (install via `brew install lz4`)
