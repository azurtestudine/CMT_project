/*
This file set the entity-based model: initial placement of households, dissonance, migration
step and Arab share in each area.
Model: Benenson, Omer & Hatna (2002)
*/

#include "common.h"

double L_jew;
double L_arab;
double in_share_jew;
double in_share_muslim;
int N_steps;

//Agent data
struct household agent_list[MAX_AGENTS];
int number_agents=0; 

// 2. Setup

// Table and Population Initialisation
void removeElement(int* arr, int* size, int index) {
    if (index < 0 || index >= *size) return;
    memmove(&arr[index], &arr[index + 1], (*size - index - 1) * sizeof(int));
    *size -= 1;
}
void addElement(int* arr, int* size, int max_size, int value) {
    if (*size>= max_size) return;
    arr[*size] = value;
    *size += 1;
}

// Places the initial households of each area in random buildings of that area and returns the number of households placed
int setup(double distribution[5*MAX_AREA],
          struct area *area_list, 
          int n_area,
          struct building *building_list,
          struct household *household_list)
{
    
    int household_count = 0;

    for (int k = 0; k < n_area; k += 1) {

        if (distribution[5*k]!=area_list[k].id_2022){
            printf("misaligned distribution at id %f of .csv file\n", distribution[5*k]);
            return -1;
        }

        int n = area_list[k].n_houses;
        int available_buildings[n];
        memcpy(available_buildings, area_list[k].house_ids, n * sizeof(int));

        double jew_percent = distribution[5*k+1] + distribution[5*k+4]; //note that the "other" category is included in this percentage
        double muslim_percent = distribution[5*k+2];
        double christian_percent = distribution[5*k+3];

        // agents are households: population of each group / mean household size (Benenson et al., table 6)
        int n_jew  = (int)ceil(area_list[k].population * jew_percent / SIZE_JEW);
        int n_muslim = (int)ceil(area_list[k].population * muslim_percent / SIZE_MUSLIM);
        int n_christian = (int)ceil(area_list[k].population * christian_percent / SIZE_CHRISTIAN);
        int n_households = n_jew + n_muslim + n_christian;

        // the buildings of the area cannot be filled over occupancy_max: if needed, scale down (same proportions)
        int area_capacity = 0;
        for (int j = 0; j < n; j += 1) {
            area_capacity += building_list[available_buildings[j] - 1].capacity;
        }
        int max_households = (int)floor(area_capacity * OCCUPANCY_MAX);  // The number of households is reduced if the area is too full.
        if (n_households > max_households) {
            double scale = (double)max_households / n_households;
            n_jew = (int)floor(n_jew * scale);
            n_muslim = (int)floor(n_muslim * scale);
            n_christian = (int)floor(n_christian * scale);
            n_households = n_jew + n_muslim + n_christian;
        }

        for (int i = 0; i < n_households; i += 1) {

            if (n == 0 || household_count >= MAX_AGENTS) {
                // every building is full: overflow, count it and stop
                fprintf(stderr, "Area %d: no housing left for %d/%d households\n",
                        area_list[k].id_2022, i, n_households);
                break;
            }

            double randomDomaine = RAND_MAX + 1.0;
            int idx = (int)floor(random() / randomDomaine * n);
            int building_selected = available_buildings[idx];

            struct building *b = &building_list[building_selected - 1];   
            struct household hshld;
            memset(&hshld, 0, sizeof hshld);
            hshld.id = household_count;
            hshld.housing_id = b->id;         

            // ethnicity
            if (i < n_jew) {
                hshld.ethnicity = Aj;
            } else if (i < n_jew + n_muslim) {
                hshld.ethnicity = Am;
            } else {
                hshld.ethnicity = Ac;
            }

            b->household_ids[b->actual_occupation] = hshld.id;
            b->actual_occupation += 1;

            if (b->actual_occupation >= b->capacity) {
                removeElement(available_buildings, &n, idx);
            }

            household_list[hshld.id] = hshld;
            household_count += 1;
        }
    }
    return household_count;
}

// 3. Model
// 3.1 Dissonance D

// Random number between 0 and 1 (1 excluded)
double random_uniform(void) {
    double randomDomaine = RAND_MAX + 1.0;
    return random() / randomDomaine;
}

double random_gaussian(void) {
    double u1 = random_uniform();
    double u2 = random_uniform();
    if (u1 < 1e-12) {
        u1 = 1e-12;  
    }
    return sqrt(-2.0 * log(u1)) * cos(2.0 * PI * u2);
}

    //Standard deviation of D
 double standard_deviation (double D) {
    return DELTA * sqrt(D * (1-D)); 
 }

// Dissonance as a normal random variable truncated on [0, 1], with the mean of table 3 (Benenson et al., eq. 4)
double random_dissonance(double mean) {
    double SD = standard_deviation(mean);
    double value = mean + SD * random_gaussian();

    while (value < 0 || value > 1) {   
        value = mean + SD * random_gaussian();
    }
    return value;
}

// Dissonance between an agent and a house (values given by each scenario, see main)
double dissonance_h [3][2];

double Dh(struct household agent, struct building b) {
    double result= random_dissonance(dissonance_h[agent.ethnicity][ORIENTAL])*(1-b.style)+ random_dissonance(dissonance_h[agent.ethnicity][BLOCK]) * b.style;
    return result;
}
// Dissonance between householder and neighbors (values given by each scenario, see main)
double dissonance_p[3][3];   

double Dp(struct household agent, struct building house) {

    //Number of agents of each identities and total
    int number_J= 0;
    int number_M=0;
    int number_C=0;

    int i=0; 
    while (i< house.nb_neighbors){
        int nearby_building_id =house.neighbors_id[i];
        struct building nearby_building = building_list[nearby_building_id -1 ]; 

        int j=0;
        while (j< nearby_building.actual_occupation){
            int nearby_resident_id= nearby_building.household_ids[j];
            struct household nearby_resident = agent_list[nearby_resident_id];

            if (nearby_resident.ethnicity == Aj) {
                number_J += 1;
            }
            if (nearby_resident.ethnicity == Am) {
                number_M += 1;
            }
            if (nearby_resident.ethnicity == Ac) {
                number_C += 1;
            }
            j += 1;

        }
        i+= 1;
    }

    int total = number_J + number_M + number_C;
    if (total== 0) {
        return 0.0;
    }

    //Fraction of agents of each ethnicities
    double fraction_J = (double) number_J / total;
    double fraction_M = (double) number_M / total;
    double fraction_C = (double) number_C / total;

    // Dp formula result
    double result= random_dissonance(dissonance_p[agent.ethnicity][Aj])*fraction_J + random_dissonance(dissonance_p[agent.ethnicity][Am])*fraction_M + random_dissonance(dissonance_p[agent.ethnicity][Ac])*fraction_C;
    return result;
}


//Overall dissonance (general formula with both Dh and Dp)
double alpha_h; //weights of each factor; given by each scenario (see main)
double alpha_p;

double dissonance_total(struct household agent, struct building house){
    return 1 - (1- alpha_h * Dh(agent, house))*(1- alpha_p * Dp(agent, house)); 
}
    
//3.2 Residential choice of an agent (in migration, out migration)

double probability_total (double D) {
        return P0 + (1- P0) * D;
    }
//3.2.1 Step 1: Marking potential migrants (probability that an agent A decides to change residence)

// Remove an agent (household) from its current building
void remove_agent(struct household agent, int index) {

    int i = 0;
    while (i < building_list[index].actual_occupation) {

        if (building_list[index].household_ids[i] == agent.id) {
            removeElement(building_list[index].household_ids,
                          &building_list[index].actual_occupation, i);
            break;   
        }

        i += 1;
    }
}

//Add an agent into its new building
void add_agent(struct household agent, int new_index) {

    addElement(building_list[new_index].household_ids, 
            &building_list[new_index].actual_occupation, building_list[new_index].capacity, agent.id );

    int new_house_id = building_list[new_index].id;
    agent_list[agent.id].housing_id = new_house_id;
    
}

int M[MAX_AGENTS];
int migrant_count=0;
int H[MAX_BUILD];
int free_building_count=0;

int candidates[MAX_AGENTS][N_CANDIDATES];       // H_A: ranked candidates (building indexes) of each migrant
double candidates_Q[MAX_AGENTS][N_CANDIDATES];  // attractiveness Q of each candidate
int number_candidates[MAX_AGENTS];

int moved[MAX_AGENTS];                          // 1 if the migrant has moved, 0 otherwise
int order[MAX_AGENTS];                          // random order of the migrants
int left_city = 0;                              // agents who left the city during this step

// Fill order with 0, 1, ..., n-1 and shuffle it (Fisher-Yates)
void shuffle_order(int n) {
    int i = 0;
    while (i < n) {
        order[i] = i;
        i += 1;
    }
    i = n - 1;
    while (i > 0) {
        int r = (int)(random_uniform() * (i + 1));
        int temp = order[i];
        order[i] = order[r];
        order[r] = temp;
        i -= 1;
    }
}

// One year of migration: marking potential migrants, in-migration, choice among 10 vacancies (in order of attractiveness), moving, and leaving the city.
// It returns the number of agents who moved.
int migration(int number_buildings) {

    //3.2.1 Step 1: Marking potential migrants, with probability P(D)
    migrant_count = 0;
    int a = 0;
    while (a < number_agents) {
        struct household agent = agent_list[a];

        if (agent.housing_id != 0) {   // housing_id = 0 means the agent is not living in the city
            int house_index = agent.housing_id - 1;
            double D = dissonance_total(agent, building_list[house_index]);
            double P = probability_total(D);

            if (random_uniform() < P) {
                addElement(M, &migrant_count, MAX_AGENTS, agent.id);
            }
        }
        a += 1;
    }

    // In-migration: new agents are 'fabricated' and appended to M (shares given by the scenario)
    int n_in = 0;
    while (n_in < N_IN_MIGRANTS && number_agents < MAX_AGENTS) {
        struct household newcomer;
        memset(&newcomer, 0, sizeof newcomer);
        newcomer.id = number_agents;
        newcomer.housing_id = 0;   // not living in the city yet

        double r = random_uniform();
        if (r < in_share_jew) {
            newcomer.ethnicity = Aj;
        } else if (r < in_share_jew + in_share_muslim) {
            newcomer.ethnicity = Am;
        } else {
            newcomer.ethnicity = Ac;
        }

        agent_list[newcomer.id] = newcomer;
        number_agents += 1;
        addElement(M, &migrant_count, MAX_AGENTS, newcomer.id);
        n_in += 1;
    }

    // Set H of all buildings with vacant dwellings
    free_building_count = 0;
    int b = 0;
    while (b < number_buildings) {
        if (building_list[b].actual_occupation < building_list[b].capacity) {
            addElement(H, &free_building_count, MAX_BUILD, b);
        }
        b += 1;
    }
    if (free_building_count == 0) {
        return 0;   // no vacancy anywhere: nobody can move
    }

    //3.2.2 Step 2: Estimating the attractiveness Q(D) = 1 - P(D) of 10 random vacancies
    int m = 0;
    while (m < migrant_count) {
        struct household agent = agent_list[M[m]];
        int house_index = agent.housing_id - 1;   
        number_candidates[m] = 0;
        moved[m] = 0;

        int k = 0;
        while (k < N_CANDIDATES) {
            int random_position = (int)(random_uniform() * free_building_count);
            int h = H[random_position];

            if (h != house_index) {  
                double D = dissonance_total(agent, building_list[h]);
                int pos = number_candidates[m];
                candidates[m][pos] = h;
                candidates_Q[m][pos] = 1 - probability_total(D);  
                number_candidates[m] += 1;
            }
            k += 1;
        }

        // Rank candidates from most to least attractive (bubble sort)
        int i = 0;
        while (i < number_candidates[m]) {
            int j = 0;
            while (j < number_candidates[m] - 1 - i) {
                if (candidates_Q[m][j] < candidates_Q[m][j + 1]) {
                    double temp_Q = candidates_Q[m][j];
                    candidates_Q[m][j] = candidates_Q[m][j + 1];
                    candidates_Q[m][j + 1] = temp_Q;

                    int temp_c = candidates[m][j];
                    candidates[m][j] = candidates[m][j + 1];
                    candidates[m][j + 1] = temp_c;
                }
                j += 1;
            }
            i += 1;
        }
        m += 1;
    }

    //3.2.3 Occupying vacant residencies, round by round
    // round 0: every migrant visits its best vacancy, round 1: its second best, etc.
    int number_moves = 0;
    int round = 0;
    while (round < N_CANDIDATES) {

        shuffle_order(migrant_count);   

        int i = 0;
        while (i < migrant_count) {
            int migrant = order[i];

            if (moved[migrant] == 0 && round < number_candidates[migrant]) {
                int h = candidates[migrant][round];

                if (building_list[h].actual_occupation < building_list[h].capacity) {   // still free?
                    double Q = candidates_Q[migrant][round];

                    if (random_uniform() < Q) {   
                        struct household agent = agent_list[M[migrant]];
                        if (agent.housing_id != 0) {   
                            remove_agent(agent, agent.housing_id - 1);
                        }
                        add_agent(agent, h);
                        moved[migrant] = 1;   // excluded from M
                        number_moves += 1;
                    }
                }
            }
            i += 1;
        }
        round += 1;
    }

    // Out-migration: residents who failed to resettle leave the city with probability L_A, otherwise stay
    // (in-migrants who failed to find a residence leave the city forever)
    left_city = 0;
    m = 0;
    while (m < migrant_count) {
        struct household agent = agent_list[M[m]];

        if (moved[m] == 0 && agent.housing_id != 0) {
            double L = L_jew;
            if (agent.ethnicity != Aj) {
                L = L_arab;
            }

            if (random_uniform() < L) {
                remove_agent(agent, agent.housing_id - 1);
                agent_list[agent.id].housing_id = 0;   
                left_city += 1;
            }
        }
        m += 1;
    }

    return number_moves;
}

// Share of Arab population in Yaffo for each iteration (in persons (population_share) and households (agent_share))
void calculate_arab_share(double *population_share, double *agent_share) {
    double pop_jew_count = 0;
    double pop_arab_count = 0;
    double a_jew_count = 0;
    double a_arab_count = 0;

    for (int a = 0; a < number_agents; a += 1) {
        if (agent_list[a].housing_id == 0) {
            continue;   
        }

        if (agent_list[a].ethnicity == Aj) {
            pop_jew_count += SIZE_JEW; 
            a_jew_count += 1;
        }
        if (agent_list[a].ethnicity == Am) {
            pop_arab_count += SIZE_MUSLIM;
            a_arab_count += 1;
        }
        if (agent_list[a].ethnicity == Ac) {
            pop_arab_count += SIZE_CHRISTIAN;
            a_arab_count += 1;
        }
    }

    *population_share = 0.0;
    *agent_share = 0.0;
    if (pop_jew_count + pop_arab_count > 0) {
        *population_share = pop_arab_count / (pop_jew_count + pop_arab_count);
    }
    if (a_jew_count + a_arab_count > 0) {
        *agent_share = a_arab_count / (a_jew_count + a_arab_count);
    }
}

// Every building is emptied, so that a new run starts from zero (buildings, areas and neighbors are read only once)
void reset_city(int number_buildings) {
    int b = 0;
    while (b < number_buildings) {
        building_list[b].actual_occupation = 0;
        b += 1;
    }
    number_agents = 0;
}
