# PiQME - Pi Quantum Metal Engine v1.1.0

## Overview
PiQME is a high-performance, cross-platform post-quantum cryptographic tool. It leverages **Commutative Supersingular Isogeny Diffie-Hellman (CSIDH)** for quantum-resistant key exchange and **ChaCha20** for massive parallel encryption.

## Platform Support
- **macOS:** Native Apple Silicon support via Metal API.
- **Linux:** Support for AMD, NVIDIA, and Intel GPUs via OpenCL.
- **CPU Fallback:** Optimized C++ fallback for systems without compatible GPUs.
- **Windows:** Explicitly not supported.

## Key Features
- **Quantum-Safe:** Built on CSIDH-512, providing a foundation resistant to quantum computing attacks.
- **Hardware Agnostic:** Automatically detects and selects the best backend (Metal > OpenCL > CPU).
- **Data Efficiency:** Built-in **LZ4 compression** reduces file sizes and linearizes data before encryption.
- **Privacy First:** Password-derived keying ensures that your files stay private.

## Getting Started

### Prerequisites
- macOS or Linux (Ubuntu/Debian recommended)
- CMake 3.10+
- LZ4 Library (`brew install lz4` or `apt-get install liblz4-dev`)
- OpenCL Drivers (for Linux GPU support)

### Installation & Build
```bash
mkdir build && cd build
cmake ..
make
```
This will generate the `piqme` binary. On macOS, it also compiles the `kernel.metallib`.

### Usage
```bash
./piqme enc sensitive_doc.pdf
./piqme dec sensitive_doc.pdf.piqme
```

## Security Disclosure
This tool is a high-performance implementation of CSIDH-512. While CSIDH is a leading candidate for post-quantum elliptic curve cryptography, it is still considered experimental in the broader cryptographic community. Use for high-stakes security should be accompanied by standard layered encryption (e.g., PGP).

## Author
**Piyush Parashar**

## License
This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
