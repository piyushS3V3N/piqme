#include <iostream>
#include <vector>
#include <fstream>
#include <unistd.h>
#include <lz4.h>
#ifdef USE_ZSTD
#include <zstd.h>
#endif
#include <termios.h>
#include <memory>
#include <cstring>
#include "csidh_types.h"
#include "compute_backend.h"

// Backend creator functions (implemented in their own files)
#ifdef USE_METAL
std::unique_ptr<ComputeBackend> create_metal_backend();
#endif

#ifdef USE_OPENCL
std::unique_ptr<ComputeBackend> create_opencl_backend();
#endif

std::unique_ptr<ComputeBackend> create_cpu_backend();

#define VERSION "1.1.0"

struct file_header {
    uint32_t magic = 0x5049514d; // 'PIQM'
    uint32_t original_size;
    uint32_t compressed_size;
    uint32_t nonce[3];
    uint16_t filename_len;
    uint8_t compression_type; // 0: LZ4, 1: Zstd
};

void print_banner() {
    std::cout << "\033[1;36m";
    std::cout << "██████╗ ██╗ ██████╗ ███╗   ███╗███████╗\n";
    std::cout << "██╔══██╗██║██╔═══██╗████╗ ████║██╔════╝\n";
    std::cout << "██████╔╝██║██║   ██║██╔████╔██║█████╗  \n";
    std::cout << "██╔═══╝ ██║██║▄▄ ██║██║╚██╔╝██║██╔══╝  \n";
    std::cout << "██║     ██║╚██████╔╝██║ ╚═╝ ██║███████╗\n";
    std::cout << "╚═╝     ╚═╝ ╚══▀▀═╝ ╚═╝     ╚═╝╚══════╝\n";
    std::cout << "\033[0m";
    std::cout << "\033[1;33m      Quantum Metal Engine v" << VERSION << "\033[0m\n";
    std::cout << "\033[1;30m   Cross-Platform Post-Quantum Suite\033[0m\n\n";
}

std::string get_password(const std::string& prompt) {
    termios oldt;
    tcgetattr(STDIN_FILENO, &oldt);
    termios newt = oldt;
    newt.c_lflag &= ~ECHO;
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    std::cout << prompt;
    std::string password;
    std::getline(std::cin, password);
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    std::cout << std::endl;
    return password;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        print_banner();
        std::cout << "USAGE:\n";
        std::cout << "  piqme enc <input_file>\n";
        std::cout << "  piqme dec <input_file.piqme>\n";
        return 0;
    }

    std::string mode = argv[1];
    std::string in_path = argv[2];

    std::unique_ptr<ComputeBackend> backend;
    
#ifdef USE_METAL
    backend = create_metal_backend();
    if (backend && !backend->initialize()) backend.reset();
#endif

#ifdef USE_OPENCL
    if (!backend) {
        backend = create_opencl_backend();
        if (backend && !backend->initialize()) backend.reset();
    }
#endif

    if (!backend) {
        backend = create_cpu_backend();
        backend->initialize();
        std::cout << "\033[1;33m[!] Warning: No compatible GPU found. Falling back to slow CPU backend.\033[0m\n";
    }

    std::cout << "[+] Using Compute Backend: " << backend->get_name() << "\n";

    csidh_params params;
    uint32_t p_limbs[16] = {0x33c6c87b, 0x1b81b905, 0x57aca835, 0xc2721bf4, 0x1f0b4f25, 0x516730cc, 0x67f35507, 0xa7aac6c5, 0x9322c9cd, 0x5afbfcc6, 0xedc88c42, 0xb42d083a, 0x5e3e4c4a, 0xfc8ab0d1, 0x740f89bf, 0x65b48e8f};
    uint32_t r2_limbs[16] = {0x2ffc1724, 0x36905b57, 0x25f1f27d, 0x67086f45, 0xd22370ca, 0x4faf3fbf, 0xbcc584b1, 0x192ea214, 0x2f5de3d0, 0x5dae03ee, 0x1776b371, 0x1e924873, 0x20e4f52d, 0xad5f166e, 0xa6f3917e, 0x4ed759ae};
    for(int i=0; i<16; i++) { params.p.limbs[i] = p_limbs[i]; params.r2.limbs[i] = r2_limbs[i]; }
    params.p_inv = 0x632e294d;

    if (mode == "enc") {
        std::string password = get_password("[?] Set encryption password: ");
        std::ifstream ifs(in_path, std::ios::binary | std::ios::ate);
        if (!ifs) { std::cerr << "[-] Error: Cannot open file " << in_path << "\n"; return -1; }
        size_t raw_size = ifs.tellg();
        ifs.seekg(0, std::ios::beg);
        std::vector<char> raw_data(raw_size);
        ifs.read(raw_data.data(), raw_size);

        int comp_size = 0;
        uint8_t comp_type = 0;
        std::vector<uint8_t> comp_buffer;

#ifdef USE_ZSTD
        size_t max_comp = ZSTD_compressBound(raw_size);
        comp_buffer.resize(max_comp);
        comp_size = ZSTD_compress(comp_buffer.data(), max_comp, raw_data.data(), raw_size, 3);
        comp_type = 1;
#else
        int max_comp = LZ4_compressBound(raw_size);
        comp_buffer.resize(max_comp);
        comp_size = LZ4_compress_default(raw_data.data(), (char*)comp_buffer.data(), raw_size, max_comp);
        comp_type = 0;
#endif
        comp_buffer.resize(comp_size);

        key_exchange_request req;
        for(int i=0; i<16; i++) req.public_key.limbs[i] = 0;
        for(size_t i=0; i < password.size(); i++) req.public_key.limbs[i % 16] ^= (uint32_t)password[i] << ((i % 4) * 8);
        req.payload.compressed_size = comp_size;
        req.payload.nonce[0] = 0x12345678; req.payload.nonce[1] = 0xABCDEF01; req.payload.nonce[2] = 0xdeadbeef;

        backend->process(params, req, comp_buffer);

        file_header header;
        header.original_size = raw_size;
        header.compressed_size = comp_size;
        header.nonce[0] = req.payload.nonce[0]; header.nonce[1] = req.payload.nonce[1]; header.nonce[2] = req.payload.nonce[2];
        header.filename_len = (uint16_t)in_path.size();
        header.compression_type = comp_type;

        std::string out_path = in_path + ".piqme";
        std::ofstream ofs(out_path, std::ios::binary);
        ofs.write((char*)&header, sizeof(file_header));
        ofs.write(in_path.c_str(), header.filename_len);
        ofs.write((char*)comp_buffer.data(), comp_size);
        std::cout << "[+] PiQME Encrypted (" << (comp_type == 1 ? "Zstd" : "LZ4") << ") -> " << out_path << "\n";
    } 
    else if (mode == "dec") {
        std::string password = get_password("[?] Enter decryption password: ");
        std::ifstream ifs(in_path, std::ios::binary);
        if (!ifs) { std::cerr << "[-] Error: Cannot open file " << in_path << "\n"; return -1; }
        file_header header;
        ifs.read((char*)&header, sizeof(file_header));
        if (header.magic != 0x5049514d) { std::cerr << "[-] Error: Invalid PiQME format.\n"; return -1; }

        std::vector<char> filename_buf(header.filename_len + 1, 0);
        ifs.read(filename_buf.data(), header.filename_len);
        std::string original_filename(filename_buf.data());

        std::vector<uint8_t> data(header.compressed_size);
        ifs.read((char*)data.data(), header.compressed_size);

        key_exchange_request req;
        for(int i=0; i<16; i++) req.public_key.limbs[i] = 0;
        for(size_t i=0; i < password.size(); i++) req.public_key.limbs[i % 16] ^= (uint32_t)password[i] << ((i % 4) * 8);
        req.payload.compressed_size = header.compressed_size;
        req.payload.nonce[0] = header.nonce[0]; req.payload.nonce[1] = header.nonce[1]; req.payload.nonce[2] = header.nonce[2];

        backend->process(params, req, data);

        std::vector<char> restored(header.original_size);
        bool success = false;
        if (header.compression_type == 1) {
#ifdef USE_ZSTD
            size_t dsize = ZSTD_decompress(restored.data(), header.original_size, data.data(), header.compressed_size);
            success = !ZSTD_isError(dsize);
#else
            std::cerr << "[-] Error: File compressed with Zstd, but Zstd support not compiled in.\n";
            return -1;
#endif
        } else {
            success = LZ4_decompress_safe((char*)data.data(), restored.data(), header.compressed_size, header.original_size) >= 0;
        }

        if (!success) {
            std::cerr << "[-] Error: Decryption failed. Incorrect password?\n";
            return -1;
        }

        std::ofstream ofs(original_filename, std::ios::binary);
        ofs.write(restored.data(), header.original_size);
        std::cout << "[+] PiQME Decrypted -> " << original_filename << "\n";
    }

    return 0;
}
