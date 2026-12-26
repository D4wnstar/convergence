#!/bin/sh
echo "-------------------------"
echo "Running clang-tidy checks"
echo "-------------------------"
echo
exec run-clang-tidy -p build -quiet
