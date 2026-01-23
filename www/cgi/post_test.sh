#!/bin/bash
echo "Content-Type: text/plain"
echo ""
echo "--- CGI POST TEST ---"
echo "Method: $REQUEST_METHOD"
echo "Content-Length: $CONTENT_LENGTH"
echo "Body:"
# Read from stdin (POST body)
cat && echo

echo -en "UUID: $(USER)"
