#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>
#include <unistd.h>

//Model limits
#define MAX_Build 2000
#define MAX_Area 100
#define MAX_Build_hshld 150  //our max is 138
#define MAX_Build_nghb 10
#define MAX_Area_build 200  //our max is 177
#define MAX_Agents 30000  // our is 14600 + room for the in-migrants (300 per year)
#define n_groups 3

//Define ethnicities 
#define Aj 0 //Aj is Jewish agent
#define Am 1 //Am is muslim Arab
#define Ac 2 //Ac is christian Arab agent

//Dissonance levels
# define zero 0.0
# define very_low 0.05
# define low 0.2
# define intermediate 0.5
# define high 0.8
# define very_high 0.95

//Define styles
#define block 0 
#define oriental 1

//Model constants
#define P0 0.05
#define delta 0.05
#define PI 3.14159265358979

//Household sizes (Benenson et al. 2002, table 6), to convert population into households
#define size_jew 2.25
#define size_muslim 4.31
#define size_christian 3.05
#define occupancy_max 0.98    // at the beginning, at most 90% of the dwellings of an area are occupied (vacancies are needed to move)

//Migration constants (Benenson et al. 2002)
#define N_candidates 10      // "several (usually 10) houses are randomly selected"
#define N_in_migrants 300    // potential in-migrants per year

//Scenario parameters: they are not #define anymore, each scenario gives its own values (see main)
double L_jew;                // probability to leave the city when failing to resettle for Jews
double L_arab;               // probability to leave the city when failing to resettle for Arabs
double in_share_jew;         // share of Jews among the in-migrants
double in_share_muslim;      // share of Muslims among the in-migrants (Christians = the rest)
int N_steps;                 // number of iterations (years) = year_end - year_start

// 0. Base code
struct household {
    int id;
    int housing_id;
    double dissonance;
    int ethnicity; // 0 jew, 1 arab muslims, 2 arab christian
};

struct building {
    int id;
    int neighbors_id[MAX_Build_nghb];
    int nb_neighbors; // Combien de voisins on a 
    int statistical_area;
    int old_statistical_area;
    int capacity;
    int actual_occupation; 
    double style;
    int household_ids[MAX_Build_hshld]; 
}; 

struct area {
    int id_2022;
    int id_1995;
    int population;
    double jew_percent;
    double muslim_percent;
    double christian_percent;
    int house_ids[MAX_Area_build];
    int n_houses; 
};

// 1. File reading
// Function prompted by AI 

// Building data
struct building building_list[MAX_Build];
int read_building(struct building * building_list) {
    FILE*f =fopen ("../data/BasicBuildingsShp_attributs.csv", "r" );
    
    if (f==NULL) {
        perror("Error");
        return -1;
    }

    // read each line
    char buffer[256];

    // skip the header line
    if (fgets(buffer, sizeof buffer, f) == NULL) {
        fclose(f);
        return -1;   // empty file
    }
    int n=0;
    while (fgets(buffer, sizeof buffer, f) != NULL) {
        buffer[strcspn(buffer, "\r\n")] = '\0';

        struct building b;
        memset(&b, 0, sizeof b);       // everything starts at 0 / NULL
        b.actual_occupation = 0;

        char *token = strtok(buffer, ",");
        if (token == NULL) continue;   // skip blank lines
        b.id = atoi(token);

        token = strtok(NULL, ",");
        b.style = 1 - atof(token);     // double! values are 0, 0.1, 0.9, 1 / in the file Nature = 1 is oriental, in the paper S = 0 is oriental

        token = strtok(NULL, ",");
        b.capacity = atoi(token);

        token = strtok(NULL, ",");
        b.statistical_area = atoi(token);

        building_list[n] = b;
        n ++;
    }

    fclose(f);
    return n; //number of buildings read
}

// Neighbors data    
int read_neighbors(struct building * building_list, int number_buildings){
    FILE*f =fopen ("../data/Neighborhoods.csv", "r" );
    
    if (f==NULL) {
        perror("Error");
        return -1;
    }

    char buffer[256];

    if (fgets(buffer, sizeof buffer, f) == NULL) {
        fclose(f);
        return -1;   
    }

    while (fgets(buffer, sizeof buffer, f) != NULL) {
        buffer[strcspn(buffer, "\r\n")] = '\0';
    
        //first number: the building we are finding the neighbors of
        char * token = strtok(buffer, ",");
        if (token == NULL) {
            continue;
        }

        int house_id= atoi(token);
        int index= house_id-1;

        if (index < 0 || index >= number_buildings) {
            continue;   //protection to ignore indexes outside our table
        }

        // next numbers: list of neighbors
        token = strtok (NULL, ",");
        while (token != NULL && building_list[index].nb_neighbors < MAX_Build_nghb) {
            int position = building_list[index].nb_neighbors;
            int index_neighbors_id= atoi(token);
            building_list[index].neighbors_id[position]= index_neighbors_id;
            building_list[index].nb_neighbors += 1;
            token = strtok(NULL, ",");
        }

    }
    fclose(f);
    return 0;
}

// Area data
struct area area_list[MAX_Area];
int read_area(struct area * area_list) {
    FILE *f = fopen("../data/yaffo_zones_final.csv", "r");   
    if (f == NULL) {
        perror("Error");
        return -1;
    }

    char buffer[8192];   // rows carry many house ids, they are LONG

    if (fgets(buffer, sizeof buffer, f) == NULL) {
        fclose(f);
        return -1;   // empty file
    }

    int n = 0;
    while (fgets(buffer, sizeof buffer, f) != NULL) {
        if (n >= MAX_Area) break;

        buffer[strcspn(buffer, "\r\n")] = '\0';

        struct area a;
        memset(&a, 0, sizeof a);

        char *token = strtok(buffer, ",");
        if (token == NULL) continue;   // skip blank lines
        a.id_2022 = atoi(token);

        token = strtok(NULL, ",");
        a.id_1995 = atoi(token);       // can be -1 (e.g. zone 731)

        token = strtok(NULL, ",");     // quarter -> not stored
        token = strtok(NULL, ",");
        a.population = atoi(token);

        // skip the 19 fixed columns between pop and house_id 
        // (jew_min ... in_model)
        for (int k = 0; k < 19; k++) {
            token = strtok(NULL, ",");
            if (token == NULL) break;
        }

        // everything left is a house id (or nothing, for zone 731)
        a.n_houses = 0;
        while ((token = strtok(NULL, ",")) != NULL) {
            if (a.n_houses >= MAX_Area_build) break;   // protect the array
            a.house_ids[a.n_houses] = atoi(token);
            a.n_houses = a.n_houses + 1;
        }
        //printf("%d\n",a.n_houses);
        area_list[n] = a;
        n = n + 1;
    }

    fclose(f);
    printf("Loaded %d areas\n", n);
    return n;
}

//Agent data
struct household agent_list[MAX_Agents];
int number_agents=0; 

// à mettre dans le terminal 
//gcc read_csv.c -o read_csv
//./read_csv

// 2. Setup
// Table and Population Initialisation

void removeElement(int* arr, int* size, int index) {
    if (index < 0 || index >= *size) return;
    memmove(&arr[index], &arr[index + 1], (*size - index - 1) * sizeof(int));
    (*size)--;
}
void addElement(int* arr, int* size, int max_size, int value) {
    if (*size>= max_size) return;
    arr[*size] = value;
    (*size)++;
}
int read_distribution(const char *filename, double *dist) {
    FILE *f = fopen(filename, "r");
    if (f == NULL) {
        perror("Error");
        return -1;
    }

    char buffer[1024];

    // skip header line
    if (fgets(buffer, sizeof buffer, f) == NULL) {
        fclose(f);
        return -1;   // empty file
    }

    int n = 0;
    while (fgets(buffer, sizeof buffer, f) != NULL) {
        if (n >= MAX_Area) break;

        buffer[strcspn(buffer, "\r\n")] = '\0';

        char *token = strtok(buffer, ",");
        // skip blank/garbage rows (e.g. your "…,,,," line)
        if (token == NULL || *token == '\0') continue;

        dist[5*n + 0] = (double)atoi(token);   // zone id, stored as double

        token = strtok(NULL, ",");
        dist[5*n + 1] = atof(token);           // jew
        token = strtok(NULL, ",");
        dist[5*n + 2] = atof(token);           // muslim
        token = strtok(NULL, ",");
        dist[5*n + 3] = atof(token);           // christ
        token = strtok(NULL, ",");
        dist[5*n + 4] = atof(token);           // other

        n++;
    }

    fclose(f);
    printf("Loaded %d distribution rows\n", n);
    return n;
}

int setup(double distribution[5*MAX_Area],
          struct area *area_list, 
          int n_area,
          struct building *building_list,
          struct household *household_list)
{
    // srandom is now called only once, in main (otherwise runs started in the same second are identical)
    int household_count = 0;
    // distribution is a table n x 5 of (stat. area, jew share, muslim share, christans & others share), where n is the number of areas

    for (int k = 0; k < n_area; k++) {

        if (distribution[5*k]!=area_list[k].id_2022){
            printf("missaligned distribution at id %f of .csv file\n", distribution[5*k]);
            return -1;
        }

        int n = area_list[k].n_houses;
        int available_buildings[n];
        memcpy(available_buildings, area_list[k].house_ids, n * sizeof(int));

        double jew_percent = distribution[5*k+1] + distribution[5*k+4];
        double muslim_percent = distribution[5*k+2];
        double christian_percent = distribution[5*k+3];

        // agents are households: population of each group / mean household size (Benenson et al., table 6)
        int n_jew  = (int)ceil(area_list[k].population * jew_percent / size_jew);
        int n_muslim = (int)ceil(area_list[k].population * muslim_percent / size_muslim);
        int n_christian = (int)ceil(area_list[k].population * christian_percent / size_christian);
        int n_households = n_jew + n_muslim + n_christian;

        // the buildings of the area cannot be filled over occupancy_max: if needed, scale down (same proportions)
        int area_capacity = 0;
        for (int j = 0; j < n; j++) {
            area_capacity += building_list[available_buildings[j] - 1].capacity;
        }
        int max_households = (int)floor(area_capacity * occupancy_max);
        if (n_households > max_households) {
            double scale = (double)max_households / n_households;
            n_jew = (int)floor(n_jew * scale);
            n_muslim = (int)floor(n_muslim * scale);
            n_christian = (int)floor(n_christian * scale);
            n_households = n_jew + n_muslim + n_christian;
        }

        for (int i = 0; i < n_households; i++) {

            if (n == 0 || household_count >= MAX_Agents) {
                // every building is full: overflow, count it and stop
                fprintf(stderr, "Area %d: no housing left for %d/%d households\n",
                        area_list[k].id_2022, i, n_households);
                break;
            }

            double randomDomaine = RAND_MAX + 1.0;
            int idx = (int)floor(random() / randomDomaine * n);
            int building_selected = available_buildings[idx];

            struct building *b = &building_list[building_selected - 1];   // house ids start at 1, indexes at 0
            struct household hshld;
            memset(&hshld, 0, sizeof hshld);
            hshld.id = household_count;
            hshld.housing_id = b->id;         // the real house id, for the CSV link

            // ethnicity: stacked thresholds, plain else for the last case
            if (i < n_jew) {
                hshld.ethnicity = Aj;
            } else if (i < n_jew + n_muslim) {
                hshld.ethnicity = Am;
            } else {
                hshld.ethnicity = Ac;
            }

            b->household_ids[b->actual_occupation] = hshld.id;
            b->actual_occupation++;

            if (b->actual_occupation >= b->capacity) {
                removeElement(available_buildings, &n, idx);
            }

            household_list[hshld.id] = hshld;
            household_count++;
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

// Random number from a normal distribution (mean 0, standard deviation 1): Box-Muller method
double random_gaussian(void) {
    double u1 = random_uniform();
    double u2 = random_uniform();
    if (u1 < 1e-12) {
        u1 = 1e-12;   // log(0) does not exist
    }
    return sqrt(-2.0 * log(u1)) * cos(2.0 * PI * u2);
}

    //Standard deviation of D
 double standard_deviation (double D) {
    return delta * sqrt(D * (1-D)); //ATTENTION Pense à compiler avec -lm à la fin (gcc main.c -o main -lm)
 }

// Dissonance as a normal random variable truncated on [0, 1], with the mean of table 3 (Benenson et al., eq. 4)
double random_dissonance(double mean) {
    double SD = standard_deviation(mean);
    double value = mean + SD * random_gaussian();

    while (value < 0 || value > 1) {   // truncated: draw again until inside [0, 1]
        value = mean + SD * random_gaussian();
    }
    return value;
}

// Dissonance between an agent and a house (values given by each scenario, see main)
double dissonance_h [3][2];

double Dh(struct household agent, struct building b) {
    double result= random_dissonance(dissonance_h[agent.ethnicity][oriental])*(1-b.style)+ random_dissonance(dissonance_h[agent.ethnicity][block]) * b.style;
    return result;
}
// Dissonance between householder and neighbors (values given by each scenario, see main)
double dissonance_p[3][3];   //every line is an agent, and each column is a neighbor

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
                number_J = number_J + 1;
            }
            if (nearby_resident.ethnicity == Am) {
                number_M = number_M + 1;
            }
            if (nearby_resident.ethnicity == Ac) {
                number_C = number_C + 1;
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
 //Component of P(D) that is independent of A's characteristics. Changes between runs

/*int residential_choice(struct household agent, struct building house, struct area neighborhood) {

    double D= dissonance_total (agent, house);
    double P= probability_total(D);
    //3.2.2 Step 2: Estimating the attractiveness Q(D) of vacancies 
    double Q= 1- P; 
}
*/
// Remove an agent (household) from its current building
void remove_agent(struct household agent, int index) {

    int i = 0;
    while (i < building_list[index].actual_occupation) {

        if (building_list[index].household_ids[i] == agent.id) {
            removeElement(building_list[index].household_ids,
                          &building_list[index].actual_occupation, i);
            break;   // agent found and removed: stop searching
        }

        i = i + 1;
    }
}

//Add an agent into its new building
void add_agent(struct household agent, int new_index) {

    addElement(building_list[new_index].household_ids, 
            &building_list[new_index].actual_occupation, building_list[new_index].capacity, agent.id );

    int new_house_id = building_list[new_index].id;
    agent_list[agent.id].housing_id = new_house_id;
    
}

int M[MAX_Agents];
int migrant_count=0;
int H[MAX_Build];
int free_building_count=0;

/*
Big function migration (all lists)
1. Potential migrants
 a. according to P(D), decide to migrate or nexttoward
 b. if does, add agent to M (set of all migrating agents)

2. Creating set of available buildings
 a. set of all houses w/ availabilities H
 b. for a in M,
   i. select randomly 10 Hi in H
   ii. put it in his special set
   iii. rank them by most attractive

3. Attribution of available buildings
  for a in m
  a. check if Hi is free
  b. try to occupate Hi
  c. if succeed
    i. remove a from M
    ii. set a new dwelling in duilding & a.ID
    iii. update H if Hi is full

4. Treating leftovers a in M
  a. try to leave with proba 1-la
*/

int candidates[MAX_Agents][N_candidates];       // H_A: ranked candidates (building indexes) of each migrant
double candidates_Q[MAX_Agents][N_candidates];  // attractiveness Q of each candidate
int number_candidates[MAX_Agents];

int moved[MAX_Agents];                          // 1 if the migrant has moved, 0 otherwise
int order[MAX_Agents];                          // random order of the migrants
int left_city = 0;                            // agents who left the city during this step

// Fill order with 0, 1, ..., n-1 and shuffle it (Fisher-Yates)
void shuffle_order(int n) {
    int i = 0;
    while (i < n) {
        order[i] = i;
        i = i + 1;
    }
    i = n - 1;
    while (i > 0) {
        int r = (int)(random_uniform() * (i + 1));
        int temp = order[i];
        order[i] = order[r];
        order[r] = temp;
        i = i - 1;
    }
}

// One time step of migration. Returns the number of agents who moved.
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
                addElement(M, &migrant_count, MAX_Agents, agent.id);
            }
        }
        a = a + 1;
    }

    // In-migration: new agents are 'fabricated' and appended to M (shares given by the scenario)
    int n_in = 0;
    while (n_in < N_in_migrants && number_agents < MAX_Agents) {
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
        number_agents = number_agents + 1;
        addElement(M, &migrant_count, MAX_Agents, newcomer.id);
        n_in = n_in + 1;
    }

    // Set H of all buildings with vacant dwellings
    free_building_count = 0;
    int b = 0;
    while (b < number_buildings) {
        if (building_list[b].actual_occupation < building_list[b].capacity) {
            addElement(H, &free_building_count, MAX_Build, b);
        }
        b = b + 1;
    }
    if (free_building_count == 0) {
        return 0;   // no vacancy anywhere: nobody can move
    }

    //3.2.2 Step 2: Estimating the attractiveness Q(D) = 1 - P(D) of 10 random vacancies
    int m = 0;
    while (m < migrant_count) {
        struct household agent = agent_list[M[m]];
        int house_index = agent.housing_id - 1;   // -1 for an in-migrant
        number_candidates[m] = 0;
        moved[m] = 0;

        int k = 0;
        while (k < N_candidates) {
            int random_position = (int)(random_uniform() * free_building_count);
            int h = H[random_position];

            if (h != house_index) {   // not its own building
                double D = dissonance_total(agent, building_list[h]);
                int pos = number_candidates[m];
                candidates[m][pos] = h;
                candidates_Q[m][pos] = 1 - probability_total(D);   // equation (3)
                number_candidates[m] = pos + 1;
            }
            k = k + 1;
        }

        // rank candidates from most to least attractive (bubble sort)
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
                j = j + 1;
            }
            i = i + 1;
        }
        m = m + 1;
    }

    //3.2.3 Occupying vacant residencies, round by round
    // round 0: every migrant visits its best vacancy, round 1: its second best, etc.
    int number_moves = 0;
    int round = 0;
    while (round < N_candidates) {

        shuffle_order(migrant_count);   // new random order at each round

        int i = 0;
        while (i < migrant_count) {
            int migrant = order[i];

            if (moved[migrant] == 0 && round < number_candidates[migrant]) {
                int h = candidates[migrant][round];

                if (building_list[h].actual_occupation < building_list[h].capacity) {   // still free?
                    double Q = candidates_Q[migrant][round];

                    if (random_uniform() < Q) {   // occupies it with probability Q
                        struct household agent = agent_list[M[migrant]];
                        if (agent.housing_id != 0) {   // a resident leaves its old building (an in-migrant has none)
                            remove_agent(agent, agent.housing_id - 1);
                        }
                        add_agent(agent, h);
                        moved[migrant] = 1;   // excluded from M
                        number_moves = number_moves + 1;
                    }
                }
            }
            i = i + 1;
        }
        round = round + 1;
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
                agent_list[agent.id].housing_id = 0;   // 0 = has left the city
                left_city ++;
            }
        }
        m = m + 1;
    }

    return number_moves;
}

// 4. Results: households of each group in each area, written in a CSV file
void write_results(struct area * area_list, int number_areas, const char *filename) {
    FILE *f = fopen(filename, "w");
    if (f == NULL) {
        perror("Error");
        return;
    }
    fprintf(f, "zone_2022,households,jew,muslim,christian,arab_fraction_households,arab_fraction_population\n");

    int k = 0;
    while (k < number_areas) {
        int number_J = 0;
        int number_M = 0;
        int number_C = 0;

        int j = 0;
        while (j < area_list[k].n_houses) {
            int index = area_list[k].house_ids[j] - 1;

            int i = 0;
            while (i < building_list[index].actual_occupation) {
                int id = building_list[index].household_ids[i];
                if (agent_list[id].ethnicity == Aj) {
                    number_J = number_J + 1;
                }
                if (agent_list[id].ethnicity == Am) {
                    number_M = number_M + 1;
                }
                if (agent_list[id].ethnicity == Ac) {
                    number_C = number_C + 1;
                }
                i = i + 1;
            }
            j = j + 1;
        }

        int total = number_J + number_M + number_C;
        double arab_households = 0.0;
        double arab_population = 0.0;
        if (total > 0) {
            arab_households = (double)(number_M + number_C) / total;
            // back to persons with the household sizes (as in the paper)
            double persons_J = number_J * size_jew;
            double persons_A = number_M * size_muslim + number_C * size_christian;
            arab_population = persons_A / (persons_J + persons_A);
        }

        fprintf(f, "%d,%d,%d,%d,%d,%f,%f\n", area_list[k].id_2022, total,
                number_J, number_M, number_C, arab_households, arab_population);
        k = k + 1;
    }

    fclose(f);
}

// Share of Arab population in Yaffo for each iteration 
double calculate_arab_share(void) {
    double jew_count = 0;
    double arab_count = 0;

    for (int a = 0; a < number_agents; a++) {
        if (agent_list[a].housing_id == 0) {
            continue;   // people that left the city or in-migrant who did not yet settle
        }

        if (agent_list[a].ethnicity == Aj) {
            jew_count = jew_count + size_jew; // as Aj is for 1 household, holding n (n=size_jew) people
        }
        if (agent_list[a].ethnicity == Am) {
            arab_count = arab_count + size_muslim;
        }
        if (agent_list[a].ethnicity == Ac) {
            arab_count = arab_count + size_christian;
        }
    }

    double total_pop = jew_count + arab_count;
    if (total_pop == 0) {
        return 0.0;   
    }

    double arab_share = arab_count / total_pop;
    return arab_share;
}

// Main- Tests, Run and Result files
void next_results_path(char *results_path, int size, const char *results_folder, const char *results_name) {
    int run = 1;
    while (1) {
        snprintf(results_path, size, "%s/results_%d_%s.csv", results_folder, run, results_name);
        FILE *f = fopen(results_path, "r");   // does this file already exist?
        if (f == NULL) {
            return;   // no: this name is free, we keep it
        }
        fclose(f);    // yes: try the next number
        run = run + 1;
    }
}

// Every building is emptied, so that a new run starts from zero (buildings, areas and neighbors are read only once)
void reset_city(int number_buildings) {
    int b = 0;
    while (b < number_buildings) {
        building_list[b].actual_occupation = 0;
        b = b + 1;
    }
    number_agents = 0;
}

// One run = what the old main did (parts 4 to 7): population, simulation, result files
int one_run(int number_buildings, int number_areas, const char *distribution_file,
            const char *results_folder, const char *results_name, const char *share_file_name) {

    reset_city(number_buildings);

    // 4. Population
    double distribution[5* MAX_Area];
    read_distribution(distribution_file, distribution);

    number_agents = setup(distribution, area_list, number_areas, building_list, agent_list);
    printf("number of agents: %d\n", number_agents);
    if (number_agents < 0) {
        return -1;  
    }

    // 6. Simulation
    FILE *share_file = fopen(share_file_name, "a");
    if (share_file == NULL) {
        perror("Error");
        return -1;
    }
    if (ftell(share_file) == 0) {   // the file is empty: first run, so we write the header
        fprintf(share_file, "iteration,arab_share\n");
    }
    fprintf(share_file, "%d,%f\n", 0, calculate_arab_share());   // initial state, before any migration

    int t = 0;
    while (t < N_steps) {
        int moves = migration(number_buildings);
        printf("step %d: %d migrants, %d moves, %d left the city\n",
            t, migrant_count, moves, left_city);

        fprintf(share_file, "%d,%f\n", t + 1, calculate_arab_share());   // arab share after this year

        t = t + 1;
    }
    fclose(share_file);

    // 7. Results
    char results_path[200];
    next_results_path(results_path, sizeof results_path, results_folder, results_name);
    write_results(area_list, number_areas, results_path);
    printf("results written in %s\n", results_path);
    return 0;
}

// Each scenario takes in different parameters and the main runs each scenario separately
int scenario(int n_runs, int number_buildings, int number_areas,
             int year_start, int year_end,
             double La_jew, double La_arab,
             double a_h, double a_p,
             double share_in_jew, double share_in_muslim,
             double dh[3][2], double dp[3][3],
             const char *distribution_file,
             const char *results_folder, const char *results_name, const char *share_file_name) {

    // parameters of this scenario
    N_steps = year_end - year_start;
    L_jew = La_jew;
    L_arab = La_arab;
    alpha_h = a_h;
    alpha_p = a_p;
    in_share_jew = share_in_jew;
    in_share_muslim = share_in_muslim;
    memcpy(dissonance_h, dh, sizeof dissonance_h);
    memcpy(dissonance_p, dp, sizeof dissonance_p);

    printf("\n===== scenario %s: %d -> %d, %d runs =====\n", results_name, year_start, year_end, n_runs);

    int run = 0;
    while (run < n_runs) {
        printf("\n--- %s, run %d/%d ---\n", results_name, run + 1, n_runs);
        if (one_run(number_buildings, number_areas, distribution_file,
                    results_folder, results_name, share_file_name) < 0) {
            return -1;
        }
        run = run + 1;
    }
    return 0;
}

int main(void){

    srandom(time(NULL) + getpid());   // only once for all the runs

    // 1. Buildings
    int number_buildings = read_building(building_list);
    printf("number of buildings: %d\n\n", number_buildings);   // expected: 1443

    printf("1. \n id: %d \n capacity: %d \n style: %f \n\n",
        building_list[0].id, building_list[0].capacity, building_list[0].style);
    printf("181. \n id: %d \n capacity: %d \n style: %f \n\n",
        building_list[180].id, building_list[180].capacity, building_list[180].style);

    // 2. Areas
    int number_areas = read_area(area_list);
    printf("number of areas: %d\n\n", number_areas);           // expected: 17

    printf("1. \n id_2022: %d \n pop: %d \n building: \n\n",
        area_list[0].id_2022, area_list[0].population);
    printf("building: %d \n\n", area_list[0].house_ids[30]);

    printf("5. \n id_2022: %d \n pop: %d \n building ids: \n\n",
        area_list[4].id_2022, area_list[4].population);

    
    // 3. Neighbors structured by AI
    read_neighbors(building_list, number_buildings);

    int neighbors_building_2 = building_list[1].nb_neighbors;       //test to see if neighbors_building works
    printf("building 2: %d neighbors\n\n", neighbors_building_2);   // expected: 3

    // ============================================================
    // SCENARIOS: fill in the parameters by hand
    // ============================================================
    int n = 10;   // number of runs per scenario

    // ---------- Scenario 1: calibration 1955 -> 1995 (Arab assimilation 2) ----------
    int year_start = 1955;
    int year_end = 1995;
    double La_jew = 0.3;
    double La_arab = 0.03;
    double a_h = 0.05;
    double a_p = 0.05;
    double share_in_jew = 2.0 / 3.0;      // Arabs:Jews = 1:2
    double share_in_muslim = 2.0 / 9.0;   // Christians:Muslims = 1:2 (Christians = the rest)
    double dh_1[3][2] = {
        [Aj] = {[oriental]= intermediate, [block]= zero}, 
        [Am]= {[oriental]= zero, [block]= low}, 
        [Ac]= {[oriental]= zero, [block]= low} 
    };
    double dp_1[3][3] = {
        [Aj] = {[Aj] = zero,         [Am] = very_high, [Ac] = high}, //every line is an agent, and each column is a neighbor
        [Am] = {[Aj] = low,         [Am] = zero,      [Ac] = very_low},
        [Ac] = {[Aj] = very_low, [Am] = low,       [Ac] = zero}
    };
    scenario(n, number_buildings, number_areas, year_start, year_end,
             La_jew, La_arab, a_h, a_p, share_in_jew, share_in_muslim, dh_1, dp_1,
             "../data/distribution_1955.csv",
             "../results/calibration", "distribution_1995", "../results/calibration/arab_share.csv");
 /*
    // ---------- Scenario 2: simulation 1995 -> 2022, parameters of the paper ----------
    year_start = 1995;
    year_end = 2022;
    La_jew = 0.3;
    La_arab = 0.03;
    a_h = 0.05;
    a_p = 0.05;
    share_in_jew = 2.0 / 3.0;
    share_in_muslim = 2.0 / 9.0;
    double dh_2[3][2] = {
        [Aj] = {[oriental]= intermediate, [block]= zero}, 
        [Am]= {[oriental]= zero, [block]= low}, 
        [Ac]= {[oriental]= zero, [block]= low} 
    };
    double dp_2[3][3] = {
        [Aj] = {[Aj] = zero,         [Am] = very_high, [Ac] = high},
        [Am] = {[Aj] = low,         [Am] = zero,      [Ac] = very_low},
        [Ac] = {[Aj] = very_low, [Am] = low,       [Ac] = zero}
    };
    scenario(n, number_buildings, number_areas, year_start, year_end,
             La_jew, La_arab, a_h, a_p, share_in_jew, share_in_muslim, dh_2, dp_2,
             "../data/distribution_1995.csv",
             "../results/simulation", "paper_distribution_2022", "../results/simulation/paper_arab_share_2022.csv");

             
    // ---------- Scenario 3: simulation 1995 -> 2022, real in-migration ----------
    year_start = 1995;
    year_end = 2022;
    La_jew = 0.3;
    La_arab = 0.03;
    a_h = 0.05;
    a_p = 0.05;
    share_in_jew = 0.85;
    share_in_muslim = 0.10;   // Christians = 0.05
    double dh_3[3][2] = {
        [Aj] = {[oriental]= intermediate, [block]= zero}, 
        [Am]= {[oriental]= zero, [block]= low}, 
        [Ac]= {[oriental]= zero, [block]= low} 
    };
    double dp_3[3][3] = {
        [Aj] = {[Aj] = zero,         [Am] = very_high, [Ac] = high},
        [Am] = {[Aj] = low,         [Am] = zero,      [Ac] = very_low},
        [Ac] = {[Aj] = very_low, [Am] = low,       [Ac] = zero}
    };
    scenario(n, number_buildings, number_areas, year_start, year_end,
             La_jew, La_arab, a_h, a_p, share_in_jew, share_in_muslim, dh_3, dp_3,
             "../data/distribution_1995.csv",
             "../results/simulation", "real_distribution_2022", "../results/simulation/real_arab_share_2022.csv");

    // ---------- Scenario 4: simulation 1995 -> 2022, real in-migration + more tolerant (real_z) ----------
    year_start = 1995;
    year_end = 2022;
    La_jew = 0.3;
    La_arab = 0.03;
    a_h = 0.05;
    a_p = 0.05;
    share_in_jew = 0.9;
    share_in_muslim = 0.067;   // Christians = 0.033
    double dh_4[3][2] = {
        [Aj] = {[oriental]= zero, [block]= zero}, 
        [Am]= {[oriental]= zero, [block]= zero}, 
        [Ac]= {[oriental]= zero, [block]= zero} 
    };
    double dp_4[3][3] = {
        [Aj] = {[Aj] = zero,         [Am] = low, [Ac] = low},
        [Am] = {[Aj] = low,         [Am] = zero,      [Ac] = very_low},
        [Ac] = {[Aj] = very_low, [Am] = low,       [Ac] = zero}
    };
    scenario(n, number_buildings, number_areas, year_start, year_end,
             La_jew, La_arab, a_h, a_p, share_in_jew, share_in_muslim, dh_4, dp_4,
             "../data/distribution_1995.csv",
             "../results/simulation", "real_z_distribution_2022", "../results/simulation/real_z_arab_share_2022.csv");

    return 0;
}
*/