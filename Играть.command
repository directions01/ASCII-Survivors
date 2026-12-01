#!/bin/sh
cd "$(dirname "$0")" || exit 1
for source in *.cpp *.h; do
    if [ ! -x ./survivors ] || [ "$source" -nt ./survivors ]; then
        clang++ -std=c++11 main.cpp enemies.cpp -o survivors || exit 1
        break
    fi
done
exec ./survivors
