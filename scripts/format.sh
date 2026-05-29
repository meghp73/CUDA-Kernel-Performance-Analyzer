#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
find include src tests -name '*.h' -o -name '*.hpp' -o -name '*.cpp' | xargs clang-format -style=file -i
