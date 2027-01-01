#!/bin/bash
cmake -S . -B build-signed  -DALLOW_SIGNED_OVERFLOW=BOOL:TRUE -DPython_EXECUTABLE=$(which python) -DCMAKE_CXX_COMPILER=g++-16 -DCMAKE_C_COMPILER=gcc-16
cmake --build build-signed
