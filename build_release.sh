#!/bin/bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release -DPython_EXECUTABLE=$(which python) -DCMAKE_CXX_COMPILER=g++-16 -DCMAKE_C_COMPILER=gcc-16
cmake --build build-release

