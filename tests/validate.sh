#!/bin/bash

# PiQME Automated Validation Script
# Performs a full round-trip test on different data types

PIQME="../piqme"
METALLIB="../kernel.metallib"
TEST_PASS="mypassword123"

echo "------------------------------------------------"
echo "  PiQME Automated Test Suite"
echo "------------------------------------------------"

# Check for binary
if [ -f "./piqme" ]; then
    PIQME="./piqme"
    METALLIB="./kernel.metallib"
elif [ -f "../build/piqme" ]; then
    PIQME="../build/piqme"
    METALLIB="../build/kernel.metallib"
elif [ -f "../piqme" ]; then
    PIQME="../piqme"
    METALLIB="../kernel.metallib"
else
    echo "[-] Error: piqme binary not found. Run 'cmake --build build' first."
    exit 1
fi

# Ensure metallib is local to where we run piqme
cp "$METALLIB" .

test_file() {
    local filename=$1
    local description=$2
    
    echo -n "[*] Testing $description... "
    
    # Encrypt
    $PIQME enc "$filename" <<< "$TEST_PASS" > /dev/null
    
    # Decrypt to a temporary location
    mv "$filename" "${filename}.orig"
    $PIQME dec "${filename}.piqme" <<< "$TEST_PASS" > /dev/null
    
    # Compare
    if cmp -s "$filename" "${filename}.orig"; then
        echo -e "\033[0;32mPASSED\033[0m"
    else
        echo -e "\033[0;31mFAILED\033[0m"
        exit 1
    fi
    
    # Cleanup
    rm "${filename}.orig" "${filename}.piqme"
}

# 1. Text File
echo "Hello World" > test_text.txt
test_file "test_text.txt" "Small Text File"
rm test_text.txt

# 2. Random Binary Data
head -c 1M </dev/urandom > test_data.bin
test_file "test_data.bin" "1MB Binary Data"
rm test_data.bin

# Cleanup
rm kernel.metallib

echo "------------------------------------------------"
echo "  All tests passed successfully!"
echo "------------------------------------------------"
