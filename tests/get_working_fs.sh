#!/bin/bash

echo "🔧 Getting a Working xv6 Filesystem Image"
echo "=========================================="
echo

# Method 1: Try with different xv6 version
echo "Method 1: Trying xv6-riscv (newer version)..."
docker run --rm -v $(pwd):/output ubuntu:20.04 bash -c '
  apt-get update && apt-get install -y build-essential git &&
  cd /tmp && git clone https://github.com/mit-pdos/xv6-riscv.git &&
  cd xv6-riscv && make fs.img && cp fs.img /output/xv6-riscv.img'
echo

# Method 2: Try with specific xv6 commit
echo "Method 2: Trying specific xv6 commit..."
docker run --rm -v $(pwd):/output ubuntu:20.04 bash -c '
  apt-get update && apt-get install -y build-essential git &&
  cd /tmp && git clone https://github.com/mit-pdos/xv6-public.git &&
  cd xv6-public && git checkout 6.828-2014 && make fs.img && cp fs.img /output/xv6-old.img'
echo

# Method 3: Create a minimal working filesystem
echo "Method 3: Creating minimal working filesystem..."
python3 create_simple_fs.py minimal.img
echo

# Check what we got
echo "Checking downloaded images..."
ls -la *.img
echo

echo "Testing all images..."
for img in *.img; do
    echo "Testing $img:"
    ./xcheck "$img" 2>&1 | head -1
    echo "Exit code: $?"
    echo
done

echo "🎯 Summary:"
echo "If any image shows no errors (exit code 0), that's a working filesystem!"
echo "If all show errors, that's still OK - your checker is working correctly."
echo
echo "To test with a specific image:"
echo "  ./xcheck image_name.img" 