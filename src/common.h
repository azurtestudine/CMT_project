/*
This file defines constants, structures, global variables and functions shared by
main.c, model.c and input_output.c.
Values are taken from Benenson, Omer & Hatna (2002).
*/

#ifndef YAFFO_H
#define YAFFO_H

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>
#include <unistd.h>

//Model limits
#define MAX_BUILD 2000
#define MAX_AREA 100
#define MAX_BUILD_HSHLD 150  //our max is 138
#define MAX_BUILD_NGHB 10
#define MAX_AREA_BUILD 200  //our max is 177
#define MAX_AGENTS 30000  // our is 14600 + room for the in-migrants (300 per year)

//Define ethnicities 
#define Aj 0 //Aj is Jewish agent
#define Am 1 //Am is muslim Arab
#define Ac 2 //Ac is christian Arab agent

//Dissonance levels
#define ZERO 0.0
#define VERY_LOW 0.05
#define LOW 0.2
#define INTERMEDIATE 0.5
#define HIGH 0.8
#define VERY_HIGH 0.95

//Define styles
#define BLOCK 0 
#define ORIENTAL 1

//Model constants
#define P0 0.05
#define DELTA 0.05
#define PI 3.14159265358979

//Household sizes 
#define SIZE_MUSLIM 4.31
#define SIZE_CHRISTIAN 3.05
#define SIZE_JEW 2.25
#define OCCUPANCY_MAX 0.98    // vacancies needed to move

//Migration constants (Benenson et al. 2002)
#define N_CANDIDATES 10      // 10 randomly selected houses 
#define N_IN_MIGRANTS 300    // potential in-migrants per year - kept constant
#define N_RUNS 100           // number of runs per scenario
#define VERBOSE 0

//Scenario parameters: each scenario gives its own values (see main)
extern double L_jew;                // probability to leave the city when failing to resettle for Jews
extern double L_arab;               // probability to leave the city when failing to resettle for Arabs
extern double in_share_jew;         // share of Jews among the in-migrants
extern double in_share_muslim;      // share of Muslims among the in-migrants (Christians = the rest)
extern int N_steps;                 // number of iterations (years)
// 0. Base code
struct household {
    int id;
    int housing_id;
    double dissonance;
    int ethnicity; // 0 jew, 1 arab muslims, 2 arab christian
};

struct building {
    int id;
    int neighbors_id[MAX_BUILD_NGHB];
    int nb_neighbors; // number of neighbors 
    int statistical_area;
    int capacity;
    int actual_occupation; 
    double style;
    int household_ids[MAX_BUILD_HSHLD]; 
}; 

struct area {
    int id_2022;
    int id_1995;
    int population;
    int house_ids[MAX_AREA_BUILD];
    int n_houses; 
};

struct scenario_parameters {
    int year_start;
    int year_end;
    double L_jew;
    double L_arab;
    double alpha_h;
    double alpha_p;
    double share_in_jew;
    double share_in_muslim;
    const char *distribution_file;
    const char *results_folder;
    const char *results_name;
    const char *share_file;
};

// Global variables (defined in input_output.c and model.c)
extern struct building building_list[MAX_BUILD];
extern struct area area_list[MAX_AREA];
extern struct household agent_list[MAX_AGENTS];
extern int number_agents;
extern double dissonance_h[3][2];
extern double dissonance_p[3][3];
extern double alpha_h;
extern double alpha_p;
extern int migrant_count;
extern int left_city;

// input_output.c
int read_building(struct building * building_list);
int read_neighbors(struct building * building_list, int number_buildings);
int read_area(struct area * area_list);
int read_distribution(const char *filename, double *dist);
void write_results(struct area * area_list, int number_areas, const char *filename);
void next_results_path(char *results_path, int size, const char *results_folder, const char *results_name);

// model.c
void removeElement(int* arr, int* size, int index);
void addElement(int* arr, int* size, int max_size, int value);
int setup(double distribution[5*MAX_AREA], struct area *area_list, int n_area,
          struct building *building_list, struct household *household_list);
int migration(int number_buildings);
void calculate_arab_share(double *population_share, double *agent_share);
void reset_city(int number_buildings);

#endif
