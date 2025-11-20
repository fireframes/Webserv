#!/bin/bash
# filepath: test_all_errors.sh

PORT=8080
HOST="localhost"

echo "==================================="
echo "Testing All Error Pages"
echo "==================================="

echo -e "\n[TEST 1] 404 - Not Found"
echo "Command: curl -s http://$HOST:$PORT/nonexistent"
curl -s "http://$HOST:$PORT/nonexistent" | grep -A 5 "error-code\|<title>"

echo -e "\n[TEST 2] 405 - Method Not Allowed"
echo "Command: curl -s -X TRACE http://$HOST:$PORT/"
curl -s -X TRACE "http://$HOST:$PORT/" | grep -A 5 "error-code\|<title>"

echo -e "\n[TEST 3] 414 - URI Too Long"
echo "Command: curl -s with 10000 character URI"
LONG_URI=$(printf 'a%.0s' {1..10000})
curl -s "http://$HOST:$PORT/$LONG_URI" 2>&1 | grep -A 5 "error-code\|<title>"

echo -e "\n[TEST 4] 501 - Not Implemented"
echo "Command: curl -s -X CONNECT http://$HOST:$PORT/"
curl -s -X CONNECT "http://$HOST:$PORT/" | grep -A 5 "error-code\|<title>"

echo -e "\n[TEST 5] 400 - Bad Request (malformed HTTP)"
echo "Command: echo with invalid HTTP format"
printf "GET / INVALID\r\nHost: $HOST\r\n\r\n" | nc $HOST $PORT | grep -A 5 "error-code\|<title>"

echo -e "\n[TEST 6] 505 - HTTP Version Not Supported"
echo "Command: echo with HTTP/2.0"
printf "GET / HTTP/2.0\r\nHost: $HOST\r\n\r\n" | nc $HOST $PORT | grep -A 5 "error-code\|<title>"

echo -e "\n[TEST 7] 413 - Request Entity Too Large"
echo "Command: curl with large POST body"
dd if=/dev/zero bs=1M count=10 2>/dev/null | curl -s -X POST "http://$HOST:$PORT/upload" --data-binary @- | grep -A 5 "error-code\|<title>"

echo -e "\n==================================="
echo "Tests Complete!"
echo "==================================="