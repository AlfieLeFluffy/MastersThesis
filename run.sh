#!/bin/bash
set -euo pipefail

echo -e "\t- Running cmake"
cmake --build build -j4
echo -e "\t- Running evaluation"
./eval/run_evaluations.sh data/eval/rect_pass.png data/kernel/ build/DeconKit run_out.tmp