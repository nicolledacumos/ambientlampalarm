#!/bin/sh
# Builds and runs the tests on this computer. No board needed.
set -e
cd "$(dirname "$0")"
SRC=../../src
FLAGS="-std=c++17 -O1 -Wall -Wextra -fsanitize=address,undefined -Istubs -I$SRC -I../../include"
LAMP="$SRC/controller.cpp $SRC/touch_buttons.cpp $SRC/room.cpp $SRC/alarm_logic.cpp"
mkdir -p build
c++ $FLAGS alarm_test.cpp $SRC/alarm_logic.cpp -o build/alarm_test
c++ $FLAGS lamp_test.cpp $LAMP -o build/lamp_test
c++ $FLAGS noise_test.cpp $LAMP -o build/noise_test
c++ $FLAGS replay.cpp $SRC/touch_buttons.cpp -o build/replay
build/alarm_test
build/lamp_test
build/noise_test
