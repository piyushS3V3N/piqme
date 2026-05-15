#include "compute_backend.h"
#include <iostream>
#include <algorithm>

class CPUBackend : public ComputeBackend {
public:
    std::string get_name() const override { return "Generic CPU (Slow)"; }

    bool initialize() override { return true; }

    bool process(csidh_params& params, key_exchange_request& req, std::vector<uint8_t>& data) override {
        // 1. Simulation of CSIDH Action (CPU side)
        // For brevity in this cross-platform demo, we simulate the workload
        // In a full implementation, we'd use the same logic as the Metal kernel
        
        // 2. Derive Key
        uint32_t key[8];
        for(int i=0; i<8; i++) key[i] = req.public_key.limbs[i] ^ 0x55555555; // Placeholder derivation

        // 3. ChaCha20
        uint32_t nonce[3] = { req.payload.nonce[0], req.payload.nonce[1], req.payload.nonce[2] };
        for (size_t i = 0; i < data.size(); i++) {
            uint32_t counter = i / 64;
            uint32_t block[16];
            chacha20_block(block, key, nonce, counter);
            
            uint32_t keystream_word = block[(i % 64) / 4];
            uint8_t keystream_byte = (keystream_word >> (8 * (i % 4))) & 0xFF;
            data[i] ^= keystream_byte;
        }
        return true;
    }

private:
    static uint32_t rotl(uint32_t a, int b) { return (a << b) | (a >> (32 - b)); }

    void quarter_round(uint32_t& a, uint32_t& b, uint32_t& c, uint32_t& d) {
        a += b; d ^= a; d = rotl(d, 16);
        c += d; b ^= c; b = rotl(b, 12);
        a += b; d ^= a; d = rotl(d, 8);
        c += d; b ^= c; b = rotl(b, 7);
    }

    void chacha20_block(uint32_t out[16], uint32_t const key[8], uint32_t const nonce[3], uint32_t counter) {
        uint32_t state[16] = {
            0x61707865, 0x3320646e, 0x79622d32, 0x6b206574,
            key[0], key[1], key[2], key[3],
            key[4], key[5], key[6], key[7],
            counter, nonce[0], nonce[1], nonce[2]
        };
        uint32_t initial[16];
        std::copy_n(state, 16, initial);

        for (int i = 0; i < 10; i++) {
            quarter_round(state[0], state[4], state[8],  state[12]);
            quarter_round(state[1], state[5], state[9],  state[13]);
            quarter_round(state[2], state[6], state[10], state[14]);
            quarter_round(state[3], state[7], state[11], state[15]);
            quarter_round(state[0], state[5], state[10], state[15]);
            quarter_round(state[1], state[6], state[11], state[12]);
            quarter_round(state[2], state[7], state[8],  state[13]);
            quarter_round(state[3], state[4], state[9],  state[14]);
        }
        for (int i = 0; i < 16; i++) out[i] = state[i] + initial[i];
    }
};

std::unique_ptr<ComputeBackend> create_cpu_backend() {
    return std::make_unique<CPUBackend>();
}

