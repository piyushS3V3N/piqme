#ifndef CSIDH_TYPES_H
#define CSIDH_TYPES_H

#ifdef __METAL_VERSION__
    #include <metal_stdlib>
    using namespace metal;
    typedef uint32_t uint32;
#elif defined(__OPENCL_VERSION__)
    typedef uint uint32;
    typedef uchar uint8_t;
#else
    #include <cstdint>
    typedef uint32_t uint32;
#endif

#define BITS 512
#define LIMBS (BITS / 32)

struct uint512 {
    uint32 limbs[LIMBS];
};

struct csidh_params {
    uint512 p;
    uint512 p_plus_1_over_4;
    uint512 r2;
    uint32 p_inv;
    uint32 l[74]; // small primes for CSIDH-512
};

struct encryption_payload {
    uint32 data_size;
    uint32 compressed_size;
    uint32 nonce[3]; // For ChaCha20
    uint8_t key[32]; // Derived from CSIDH
};

struct key_exchange_request {
    uint512 public_key; // Coefficient A of Montgomery curve y^2 = x^3 + Ax^2 + x
    int8_t private_key[74]; // exponents
    uint512 shared_secret; // Resulting A'
    encryption_payload payload;
};

#endif // CSIDH_TYPES_H
