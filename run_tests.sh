#!/bin/sh
cd "$(dirname "$0")" && mkdir -p build && c++ -std=c++17 -Wall -Wextra -Werror tests/test.cpp -o build/test && ./build/test
