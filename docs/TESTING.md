# PiQME Testing Scenarios & Validation

## Test Suite Overview
To ensure the integrity of the PiQME engine, the following test scenarios should be executed regularly.

### 1. Functional Tests
| Test Case | Description | Expected Result |
|-----------|-------------|-----------------|
| **Round-trip Text** | Encrypt and decrypt a small .txt file | Original file matches restored file exactly. |
| **Large Binary** | Encrypt a >100MB video or PDF file | Successful parallel processing on GPU, no memory leaks. |
| **Password Mismatch** | Attempt decryption with an incorrect password | Tool reports "Decryption failed" or outputs garbage (validated via LZ4). |
| **Empty File** | Attempt to encrypt a 0-byte file | Tool handles the edge case gracefully. |

### 2. Integrity Tests
- **Magic Byte Check:** Manually corrupt the first 4 bytes of a `.piqme` file. The tool should report `Invalid PiQME file format`.
- **Header Corruption:** Modify the `compressed_size` in the header. The tool should fail the LZ4 decompression stage.

### 3. Performance Benchmarks
- **Throughput:** Measure time for 1GB file encryption.
- **Latency:** Measure overhead for small file (<1KB) operations.

## Running Automated Tests
A basic validation script is provided in `tests/validate.sh`. It performs a full round-trip on a variety of file types.

```bash
chmod +x tests/validate.sh
./tests/validate.sh
```
