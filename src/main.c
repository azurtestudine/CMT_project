/*
This file defines the three scenarios (calibration betwee 1955-1995, two simulations scenarios between 1995-2022),
runs each of them N_RUNS (n=100) times and writes the results in results/.
* Model: Benenson, Omer & Hatna (2002)
*/

 #include "common.h"

// One run: places the initial households, simulates N_steps years and writes the results.
int one_run(int number_buildings, int number_areas, double *distribution,
            const char *results_folder, const char *results_name, const char *share_file_name) {

    reset_city(number_buildings);

    // Population
    number_agents = setup(distribution, area_list, number_areas, building_list, agent_list);
    if (number_agents < 0) {
        return -1;  
    }

    // Simulation
    FILE *share_file = fopen(share_file_name, "a");
    if (share_file == NULL) {
        perror("Error");
        return -1;
    }
    if (ftell(share_file) == 0) {   
        fprintf(share_file, "iteration,population_share,agent_share\n");
    }
    double population_share;
    double agent_share;
    calculate_arab_share(&population_share, &agent_share);
    fprintf(share_file, "%d,%f,%f\n", 0, population_share, agent_share);   

    int t = 0;
    while (t < N_steps) {
        int moves = migration(number_buildings);
        if (VERBOSE) {
            printf("step %d: %d migrants, %d moves, %d left the city\n",
                t, migrant_count, moves, left_city);
        }

        calculate_arab_share(&population_share, &agent_share);
        fprintf(share_file, "%d,%f,%f\n", t + 1, population_share, agent_share);   

        t += 1;
    }
    fclose(share_file);

    // Results
    char results_path[200];
    next_results_path(results_path, sizeof results_path, results_folder, results_name);
    write_results(area_list, number_areas, results_path);
    return 0;
}

// Each scenario takes in different parameters and the dissonance tables dh and dp, and the main runs each scenario separately N_RUNS times. 
int scenario(int n_runs, int number_buildings, int number_areas,
             struct scenario_parameters p, double dh[3][2], double dp[3][3]) {

    // parameters of this scenario
    N_steps = p.year_end - p.year_start;
    L_jew = p.L_jew;
    L_arab = p.L_arab;
    alpha_h = p.alpha_h;
    alpha_p = p.alpha_p;
    in_share_jew = p.share_in_jew;
    in_share_muslim = p.share_in_muslim;
    memcpy(dissonance_h, dh, sizeof dissonance_h);
    memcpy(dissonance_p, dp, sizeof dissonance_p);

    double distribution[5* MAX_AREA];
    if (read_distribution(p.distribution_file, distribution) < 0) {
        return -1;
    }

    printf("\n===== scenario %s: %d -> %d, %d runs =====\n", p.results_name, p.year_start, p.year_end, n_runs);

    int run = 0;
    while (run < n_runs) {
        if (one_run(number_buildings, number_areas, distribution,
                    p.results_folder, p.results_name, p.share_file) < 0) {
            return -1;
        }
        printf("%s: run %d/%d done\n", p.results_name, run + 1, n_runs);
        run += 1;
    }
    return 0;
}

// Reads the buildings, areas and neighbours once, then runs every scenario of the table (with different in migration).
int main(void){

    srandom(time(NULL) + getpid());   

    // 1. Buildings
    int number_buildings = read_building(building_list);
    printf("number of buildings: %d\n", number_buildings);   // expected: 1443

    // 2. Areas
    int number_areas = read_area(area_list);
    printf("number of areas: %d\n", number_areas);           // expected: 17

    // 3. Neighbors structured by AI
    if (number_buildings < 0 || number_areas < 0 || read_neighbors(building_list, number_buildings) < 0) {
        return 1;
    }

    double dh_aa2[3][2] = {
        [Aj] = {[ORIENTAL]= INTERMEDIATE, [BLOCK]= ZERO}, 
        [Am]= {[ORIENTAL]= ZERO, [BLOCK]= LOW}, 
        [Ac]= {[ORIENTAL]= ZERO, [BLOCK]= LOW} 
    };
    double dp_aa2[3][3] = {
        [Aj] = {[Aj] = ZERO,         [Am] = VERY_HIGH, [Ac] = HIGH}, 
        [Am] = {[Aj] = LOW,         [Am] = ZERO,      [Ac] = VERY_LOW},
        [Ac] = {[Aj] = VERY_LOW, [Am] = LOW,       [Ac] = ZERO}
    };

    // ============================================================
    // SCENARIOS
    // ============================================================
    struct scenario_parameters scenarios[] = {
        // ---------- Scenario 1: calibration 1955 -> 1995 (Arab assimilation 2) ----------
        // Arabs:Jews = 1:2
        // Christians:Muslims = 1:2 (Christians = the rest)
        {.year_start = 1955, .year_end = 1995, .L_jew = 0.3, .L_arab = 0.03, .alpha_h = 0.05, .alpha_p = 0.05,
         .share_in_jew = 2.0 / 3.0, .share_in_muslim = 2.0 / 9.0,
         .distribution_file = "../data/distribution_1955.csv", .results_folder = "../results/calibration",
         .results_name = "distribution_1995", .share_file = "../results/calibration/arab_share.csv"},

        // ---------- Scenario 2: simulation 1995 -> 2022, parameters of the paper ----------
        {.year_start = 1995, .year_end = 2022, .L_jew = 0.3, .L_arab = 0.03, .alpha_h = 0.05, .alpha_p = 0.05,
         .share_in_jew = 2.0 / 3.0, .share_in_muslim = 2.0 / 9.0,
         .distribution_file = "../data/distribution_1995.csv", .results_folder = "../results/simulation",
         .results_name = "paper_distribution_2022", .share_file = "../results/simulation/paper_arab_share_2022.csv"},

        // ---------- Scenario 3: simulation 1995 -> 2022, real in-migration ----------
        // Christians = 0.05
        {.year_start = 1995, .year_end = 2022, .L_jew = 0.3, .L_arab = 0.03, .alpha_h = 0.05, .alpha_p = 0.05,
         .share_in_jew = 0.85, .share_in_muslim = 0.10,
         .distribution_file = "../data/distribution_1995.csv", .results_folder = "../results/simulation",
         .results_name = "real_distribution_2022", .share_file = "../results/simulation/real_arab_share_2022.csv"}
    };
    int n_scenarios = sizeof scenarios / sizeof scenarios[0];

    int s = 0;
    while (s < n_scenarios) {
        if (scenario(N_RUNS, number_buildings, number_areas, scenarios[s], dh_aa2, dp_aa2) < 0) {
            return 1;
        }
        s += 1;
    }
    return 0;
}
