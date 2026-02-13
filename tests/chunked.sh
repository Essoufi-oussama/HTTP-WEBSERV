#!/bin/bash

echo "=== Test 1: Small file with chunked encoding ==="
echo "test content" > /tmp/test.txt
curl -X POST http://localhost:8050/upload \
  -H "Transfer-Encoding: chunked" \
  -F "file=@/tmp/test.txt" \
  -v

echo ""
echo "=== Test 2: Multiple files with chunked encoding ==="
curl -X POST http://localhost:8050/upload \
  -H "Transfer-Encoding: chunked" \
  -F "file1=@/tmp/test.txt" \
  -F "file2=@/tmp/test.txt" \
  -v

echo ""
echo "=== Test 3: File + fields with chunked encoding ==="
curl -X POST http://localhost:8050/upload \
  -H "Transfer-Encoding: chunked" \
  -F "file=@/tmp/test.txt" \
  -F "name=testuser" \
  -v

echo ""
echo "=== Test 4: JPEG file with chunked encoding ==="
curl -X POST http://localhost:8050/upload \
  -H "Transfer-Encoding: chunked" \
  -F "file=@download.jpeg" \
  -v

echo ""
echo "=== Test 5: Larger file with chunked encoding ==="
dd if=/dev/zero of=/tmp/big.bin bs=1024 count=10  # 10KB
curl -X POST http://localhost:8050/upload \
  -H "Transfer-Encoding: chunked" \
  -F "file=@/tmp/big.bin" \
  -v

echo ""
echo "=== Test 6: Very large file with chunked encoding ==="
dd if=/dev/urandom of=/tmp/verybig.bin bs=1024 count=100  # 100KB
curl -X POST http://localhost:8050/upload \
  -H "Transfer-Encoding: chunked" \
  -F "file=@/tmp/verybig.bin" \
  -v

rm /tmp/test.txt /tmp/big.bin /tmp/verybig.bin