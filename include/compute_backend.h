#ifndef COMPUTE_BACKEND_H
#define COMPUTE_BACKEND_H

#include "csidh_types.h"
#include <vector>
#include <string>
#include <memory>
class ComputeBackend {
public:
    virtual ~ComputeBackend() = default;
    virtual bool initialize() = 0;
    virtual std::string get_name() const = 0;
    virtual bool process(csidh_params& params, key_exchange_request& req, std::vector<uint8_t>& data) = 0;
};

#endif // COMPUTE_BACKEND_H
