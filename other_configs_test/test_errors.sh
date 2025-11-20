#!/bin/bash

echo "Testing Error Handling..."

configs=(
    "test_missing_semicolon.conf"
    "test_invalid_port.conf" 
    "test_negative_port.conf"
    "test_missing_brace.conf"
    "test_unknown_directive.conf"
    "test_empty_values.conf"
    "test_invalid_autoindex.conf"
    "test_empty_location_path.conf"
    "test_unknown_location_directive.conf"
    "test_missing_listen.conf"
    "test_empty_file.conf"
    "test_no_server_block.conf"
    "test_empty_index_directive.conf"
    "test_multiple_errors.conf"
    "test_valid_config.conf"
)

for config in "${configs[@]}"; do
    echo "--- Testing $config ---"
    ./webserver_config_parsing_test.out "./other_configs_test/$config" 2>&1 | head -3
    echo ""
done
