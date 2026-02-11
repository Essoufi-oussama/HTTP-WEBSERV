#!/bin/bash

echo "=== Test 1: Small file ==="
echo "test content" > /tmp/test.txt
curl -X POST http://localhost:5050/upload -F "file=@/tmp/test.txt" -v

echo ""
echo "=== Test 2: Multiple files ==="
curl -X POST http://localhost:5050/upload \
  -F "file1=@/tmp/test.txt" \
  -F "file2=@/tmp/test.txt" \
  -v

echo ""
echo "=== Test 3: File + fields ==="
curl -X POST http://localhost:5050/upload \
  -F "file=@/tmp/test.txt" \
  -F "name=testuser" \
  -v

echo ""
echo "=== Test 63: File + fields ==="
curl -X POST http://localhost:5050/upload \
  -F "file=@download.jpeg" 
  -v

echo ""
echo "=== Test 4: Larger file ==="
dd if=/dev/zero of=/tmp/big.bin bs=1024 count=10  # 10KB
curl -X POST http://localhost:5050/upload -F "file=@/tmp/big.bin" -v

rm /tmp/test.txt /tmp/big.bin