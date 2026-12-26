#!/bin/sh
echo "-------------------------"
echo "Running clang-tidy checks"
echo "-------------------------"
echo
run-clang-tidy -p build -quiet
