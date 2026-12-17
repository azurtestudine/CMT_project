#!/bin/bash
# -----------------------------------------------------------------------------------------------
# run.sh - runs the whole project and reproduces the results of the report
#   1. compiles the C model (src/main.c, model.c, input_output.c -> bin/main)
#   2. empties the old results (otherwise the new runs are added to the old ones)
#   3. runs every scenario (N_RUNS = 100 runs each, see src/common.h)
#   4. combines the runs and draws the graphs with MATLAB (results/combined, results/figures)
# Usage, from anywhere: bash bin/run.sh
# -----------------------------------------------------------------------------------------------
set -e                                   # stop at the first error
cd "$(dirname "$0")/.."                  # project root

# MATLAB of the SIE Linux VDI; otherwise the matlab found in the PATH
MATLAB=/usr/local/bin/matlab-2021b
if [ ! -x "$MATLAB" ]; then
    MATLAB=matlab
fi

# 1. compile
gcc -Wall -O2 -o bin/main src/main.c src/model.c src/input_output.c -lm

# 2. empty the old results
rm -rf results/calibration results/simulation results/combined
mkdir -p results/calibration results/simulation

# 3. run the model (paths in main.c are relative: ../data and ../results)
cd bin
./main
cd ..

# 4. combine the runs and draw the graphs (the MATLAB scripts are run from src/)
cd src
"$MATLAB" -nodisplay -nosplash -batch "combine_results; graphs"
