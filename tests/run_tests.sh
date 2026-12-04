#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
CXX=${CXX:-g++}
FLAGS=(-std=c++11 -Wall -Wextra -Werror -IHAB_OBDH)
"$CXX" "${FLAGS[@]}" tests/test_mission.cpp HAB_OBDH/MissionControl.cpp -o "$TMP/mission"
"$TMP/mission"
"$CXX" "${FLAGS[@]}" -Itests/mocks tests/test_persistence.cpp HAB_OBDH/Persistence.cpp -o "$TMP/persistence"
"$TMP/persistence"
"$CXX" "${FLAGS[@]}" tests/test_tasks.cpp HAB_OBDH/MissionControl.cpp HAB_OBDH/TaskControl.cpp -o "$TMP/tasks"
"$TMP/tasks"
"$CXX" "${FLAGS[@]}" tests/test_nmea.cpp -o "$TMP/nmea"
"$TMP/nmea"
