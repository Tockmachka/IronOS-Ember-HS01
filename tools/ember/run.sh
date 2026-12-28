#!/bin/sh
set -e
cd "$(dirname "$0")/../.."
mkdir -p tools/ember/out
E=source/Core/Threads/UI/ember
g++ -std=c++17 -Wall -Itools/ember/stub -I$E tools/ember/host.cpp $E/EmberCore.cpp -o tools/ember/out/host
tools/ember/out/host
