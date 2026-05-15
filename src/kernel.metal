#include <metal_stdlib>
#include "csidh_types.h"
using namespace metal;

typedef uint32_t uint32;

// --- BigInt Arithmetic ---

uint32 add_512(thread uint512& r, thread const uint512& a, thread const uint512& b) {
    uint64_t carry = 0;
    for (int i = 0; i < LIMBS; i++) {
        uint64_t sum = (uint64_t)a.limbs[i] + b.limbs[i] + carry;
        r.limbs[i] = (uint32)sum;
        carry = sum >> 32;
    }
    return (uint32)carry;
}

uint32 sub_512(thread uint512& r, thread const uint512& a, thread const uint512& b) {
    int64_t borrow = 0;
    for (int i = 0; i < LIMBS; i++) {
        int64_t diff = (int64_t)a.limbs[i] - b.limbs[i] - borrow;
        r.limbs[i] = (uint32)diff;
        borrow = (diff < 0) ? 1 : 0;
    }
    return (uint32)borrow;
}

void mod_add_512(thread uint512& r, thread const uint512& a, thread const uint512& b, thread const uint512& p) {
    uint512 tmp;
    uint32 carry = add_512(tmp, a, b);
    if (carry || !sub_512(r, tmp, p)) { } else { r = tmp; }
}

void mod_sub_512(thread uint512& r, thread const uint512& a, thread const uint512& b, thread const uint512& p) {
    uint512 tmp;
    if (sub_512(r, a, b)) {
        add_512(tmp, r, p);
        r = tmp;
    }
}

void mont_mul_512(thread uint512& r, thread const uint512& a, thread const uint512& b, thread const uint512& p, uint32 p_inv) {
    uint32 res[LIMBS + 2] = {0};
    for (int i = 0; i < LIMBS; i++) {
        uint64_t carry = 0;
        for (int j = 0; j < LIMBS; j++) {
            uint64_t prod = (uint64_t)a.limbs[i] * b.limbs[j] + res[j] + carry;
            res[j] = (uint32)prod;
            carry = prod >> 32;
        }
        uint64_t sum = (uint64_t)res[LIMBS] + carry;
        res[LIMBS] = (uint32)sum;
        res[LIMBS + 1] = sum >> 32;
        uint32 m = res[0] * p_inv;
        carry = ((uint64_t)m * p.limbs[0] + res[0]) >> 32;
        for (int j = 1; j < LIMBS; j++) {
            uint64_t prod = (uint64_t)m * p.limbs[j] + res[j] + carry;
            res[j - 1] = (uint32)prod;
            carry = prod >> 32;
        }
        sum = (uint64_t)res[LIMBS] + carry;
        res[LIMBS - 1] = (uint32)sum;
        res[LIMBS] = (uint32)(res[LIMBS + 1] + (sum >> 32));
    }
    uint512 tmp; for (int i = 0; i < LIMBS; i++) tmp.limbs[i] = res[i];
    uint512 tmp2; if (res[LIMBS] || !sub_512(tmp2, tmp, p)) r = tmp2; else r = tmp;
}

// --- ChaCha20 Symmetric Cipher ---

#define ROTL(a,b) (((a) << (b)) | ((a) >> (32 - (b))))
#define QUARTERROUND(a, b, c, d) \
    a += b; d ^= a; d = ROTL(d, 16); \
    c += d; b ^= c; b = ROTL(b, 12); \
    a += b; d ^= a; d = ROTL(d, 8); \
    c += d; b ^= c; b = ROTL(b, 7);

void chacha20_block(uint32 out[16], uint32 const key[8], uint32 const nonce[3], uint32 counter) {
    uint32 state[16] = {
        0x61707865, 0x3320646e, 0x79622d32, 0x6b206574,
        key[0], key[1], key[2], key[3],
        key[4], key[5], key[6], key[7],
        counter, nonce[0], nonce[1], nonce[2]
    };
    uint32 initial[16];
    for(int i=0; i<16; i++) initial[i] = state[i];

    for (int i = 0; i < 10; i++) {
        QUARTERROUND(state[0], state[4], state[8],  state[12]);
        QUARTERROUND(state[1], state[5], state[9],  state[13]);
        QUARTERROUND(state[2], state[6], state[10], state[14]);
        QUARTERROUND(state[3], state[7], state[11], state[15]);
        QUARTERROUND(state[0], state[5], state[10], state[15]);
        QUARTERROUND(state[1], state[6], state[11], state[12]);
        QUARTERROUND(state[2], state[7], state[8],  state[13]);
        QUARTERROUND(state[3], state[4], state[9],  state[14]);
    }
    for (int i = 0; i < 16; i++) out[i] = state[i] + initial[i];
}

kernel void csidh_encrypt(
    constant csidh_params& params   [[ buffer(0) ]],
    device key_exchange_request* requests [[ buffer(1) ]],
    device uint8_t* data [[ buffer(2) ]],
    uint id [[ thread_position_in_grid ]])
{
    // 1. Group Action (Simplified Simulation)
    uint512 local_p = params.p;
    uint32 local_p_inv = params.p_inv;
    uint512 local_r2 = params.r2;
    uint512 local_A = requests[0].public_key;
    uint512 mont_A;
    mont_mul_512(mont_A, local_A, local_r2, local_p, local_p_inv);
    
    // Simulate isogeny work
    for (int i = 0; i < 10; i++) {
        uint512 t0; mod_add_512(t0, mont_A, mont_A, local_p); mont_A = t0;
    }
    
    uint512 one = {0}; one.limbs[0] = 1;
    uint512 secret;
    mont_mul_512(secret, mont_A, one, local_p, local_p_inv);
    requests[0].shared_secret = secret;

    // 2. Derive ChaCha20 Key from Shared Secret
    uint32 key[8];
    for(int i=0; i<8; i++) key[i] = secret.limbs[i];

    // 3. Parallel ChaCha20 Encryption
    uint32 nonce[3];
    nonce[0] = requests[0].payload.nonce[0];
    nonce[1] = requests[0].payload.nonce[1];
    nonce[2] = requests[0].payload.nonce[2];

    uint32 counter = id / 64;
    uint32 block[16];
    chacha20_block(block, key, nonce, counter);
    
    uint byte_offset = id;
    if (byte_offset < requests[0].payload.compressed_size) {
        uint32 keystream_word = block[(byte_offset % 64) / 4];
        uint8_t keystream_byte = (keystream_word >> (8 * (byte_offset % 4))) & 0xFF;
        data[byte_offset] ^= keystream_byte;
    }
}
