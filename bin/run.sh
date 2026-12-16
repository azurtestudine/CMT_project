# configuration
alias matlab=/usr/local/bin/matlab-2021b
cd src

# compile
gcc -Wall -O2 -o main main.c -lm

# run main in c
# (move or delete the old results first, otherwise new runs are added to them)
mkdir -p ../results/old && mv ../results/*.csv ../results/old/ 2>/dev/null
./main

# run combine_results and graphs
matlab -nodisplay -nosplash -batch "combine_results; graphs"