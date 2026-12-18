#!/bin/bash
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
