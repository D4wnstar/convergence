#!/bin/sh
echo "---------------------------"
echo "Running clang-format checks"
echo "---------------------------"
echo
git ls-files "*.cpp" "*.hpp" | xargs clang-format --dry-run -Werror --style=file