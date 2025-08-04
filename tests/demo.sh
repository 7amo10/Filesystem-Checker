#!/bin/bash

echo "=== xv6 Filesystem Checker Demo ==="
echo

# Test 1: Basic functionality
echo "1. Testing basic functionality..."
echo "   Usage error:"
./xcheck 2>&1 || true
echo

echo "   File not found:"
./xcheck nonexistent.img 2>&1 || true
echo

# Test 2: Test with our generated images
echo "2. Testing with generated filesystem images..."
echo

if [ -f "test.img" ]; then
    echo "   Testing minimal filesystem (test.img):"
    ./xcheck test.img 2>&1 || true
    echo
fi

if [ -f "fs.img" ]; then
    echo "   Testing larger filesystem (fs.img):"
    ./xcheck fs.img 2>&1 || true
    echo
fi

# Test 3: Show how to get proper xv6 filesystem images
echo "3. How to get proper xv6 filesystem images:"
echo
echo "   Option A: Download xv6 source and build:"
echo "   git clone https://github.com/mit-pdos/xv6-public.git"
echo "   cd xv6-public"
echo "   make fs.img"
echo "   cp fs.img /path/to/your/checker/"
echo

echo "   Option B: Use xv6-riscv (newer version):"
echo "   git clone https://github.com/mit-pdos/xv6-riscv.git"
echo "   cd xv6-riscv"
echo "   make fs.img"
echo "   cp fs.img /path/to/your/checker/"
echo

echo "   Option C: Create corrupted images for testing:"
echo "   # Copy a good fs.img and manually corrupt it"
echo "   cp fs.img corrupted.img"
echo "   # Use hex editor to corrupt specific bytes"
echo

# Test 4: Show repair mode
echo "4. Repair mode demonstration:"
echo "   ./xcheck -r filesystem.img"
echo "   This will attempt to repair lost inodes by moving them to lost_found directory"
echo

# Test 5: Show all error types
echo "5. Error types the checker can detect:"
echo "   - bad inode"
echo "   - bad direct address in inode"
echo "   - bad indirect address in inode"
echo "   - root directory does not exist"
echo "   - directory not properly formatted"
echo "   - address used by inode but marked free in bitmap"
echo "   - bitmap marks block in use but it is not in use"
echo "   - direct address used more than once"
echo "   - indirect address used more than once"
echo "   - inode marked use but not found in a directory"
echo "   - inode referred to in directory but marked free"
echo "   - bad reference count for file"
echo "   - directory appears more than once in file system"
echo "   - parent directory mismatch"
echo "   - inaccessible directory exists"
echo

# Test 6: Show project structure
echo "6. Project structure:"
echo "   xcheck.c              - Main implementation"
echo "   include/fs.h          - xv6 filesystem structures"
echo "   Makefile              - Build system"
echo "   README.md             - Project documentation"
echo "   PROJECT.md            - Implementation details"
echo "   QUICK_REFERENCE.md    - Quick reference guide"
echo "   test.sh               - Basic tests"
echo "   demo.sh               - This demo script"
echo "   create_fs.py          - Filesystem image creator"
echo "   create_simple_fs.py   - Minimal filesystem creator"
echo

echo "=== Demo Complete ==="
echo
echo "To get a working xv6 filesystem image:"
echo "1. Clone xv6 source: git clone https://github.com/mit-pdos/xv6-public.git"
echo "2. Build filesystem: cd xv6-public && make fs.img"
echo "3. Copy to this directory: cp fs.img ."
echo "4. Test: ./xcheck fs.img"
echo
echo "The checker implements 14 different consistency checks and can repair lost inodes!" 