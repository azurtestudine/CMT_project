#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>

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
#define oriental 0
#define block 1 

//Model constants
#define P0 0.05
#define delta 0.05
#define PI 3.14159265358979

//Household sizes (Benenson et al. 2002, table 6), to convert population into households
#define size_jew 2.25
#define size_muslim 4.31
#define size_christian 3.05
#define occupancy_max 0.9    // at the beginning, at most 90% of the dwellings of an area are occupied (vacancies are needed to move)

//Migration constants (Benenson et al. 2002)
#define N_candidates 10      // "several (usually 10) houses are randomly selected"
#define L_jew 0.1            // probability to leave the city when failing to resettle for Jews
#define L_arab 0.01          // probability to leave the city when failing to resettle for Arabs
#define N_in_migrants 300    // potential in-migrants per year (ratios are Arabs:Jews = 1:2, Christians:Muslims = 1:2)
#define N_steps 40           // number of iterations (years)

// 0. base code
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
        b.style = atof(token);         // double! values are 0, 0.1, 0.9, 1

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
        return 1;
    }

    char buffer[256];

    if (fgets(buffer, sizeof buffer, f) == NULL) {
        fclose(f);
        return 1;   // empty file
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
        printf("%d\n",a.n_houses);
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
    srandom(time(NULL));
    int household_count = 0;
    // distribution is a table n x 5 of (stat. area, jew share, muslim share, christans & others share), where n is the number of areas

    for (int k = 0; k < n_area; k++) {

        if (distribution[5*k]!=area_list[k].id_2022){
            printf("missaligned distribution at id %f of .csv file\n", distribution[5*k]);
            return 1;
        }

        int n = area_list[k].n_houses;
        int available_buildings[n];
        memcpy(available_buildings, area_list[k].house_ids, n * sizeof(int));

        double jew_percent = distribution[5*k+1] + distribution[5*k+4];
        double muslim_percent = distribution[5*k+2];
        double christian_percent = distribution[5*k+3];

        int n_jew  = (int)ceil(area_list[k].population * jew_percent);
        int n_muslim = (int)ceil(area_list[k].population * muslim_percent);

        for (int i = 0; i < area_list[k].population; i++) {

            if (n == 0) {
                // every building is full: overflow, count it and stop
                fprintf(stderr, "Area %d: no housing left for %d/%d people\n",
                        area_list[k].id_2022, i, area_list[k].population);
                break;
            }

            double randomDomaine = RAND_MAX + 1.0;
            int idx = (int)floor(random() / randomDomaine * n);
            int building_selected = available_buildings[idx];

            struct building *b = &building_list[building_selected -1];
            struct household hshld;
            memset(&hshld, 0, sizeof hshld);
            household_count ++;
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

// Dissonance between an agent and a house
double dissonance_h [3][2] = {
    [Aj] = {[oriental]= intermediate, [block]= zero}, 
    [Am]= {[oriental]= zero, [block]= high}, 
    [Ac]= {[oriental]= zero, [block]= high} 
};

double Dh(struct household agent, struct building b) {
    double result= dissonance_h[agent.ethnicity][oriental]*(1-b.style)+ dissonance_h[agent.ethnicity][block] * b.style;
    return result;
}
// Dissonance between householder and neighbors
double dissonance_p[3][3] = {
    [Aj] = {[Aj] = zero,         [Am] = very_high, [Ac] = high}, //every line is an agent, and each column is a neighbor
    [Am] = {[Aj] = high,         [Am] = zero,      [Ac] = very_low},
    [Ac] = {[Aj] = intermediate, [Am] = low,       [Ac] = zero}
};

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
    double result= dissonance_p[agent.ethnicity][Aj]*fraction_J + dissonance_p[agent.ethnicity][Am]*fraction_M + dissonance_p[agent.ethnicity][Ac]*fraction_C;
    return result;
}


//Overall dissonance (general formula with both Dh and Dp)
double alpha_h= 1; //weights of each factor; change each run 
double alpha_p= 1; 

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


    //residential choice
    //double randomDomaine = 10;
    //double removal= random()/randomDomaine;

    //if (removal < P) {}


    //Standard deviation of D
    //3.2.3 Occupying vacant residencies 
 double standard_deviation (double D) {
    return delta * sqrt(D * (1-D)); //ATTENTION Pense à compiler avec -lm à la fin (gcc main.c -o main -lm)
 }

// double SD= standard_deviation(D);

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

// Main 
int main(void){

    // 1. Buildings
    int number_buildings = read_building(building_list);
    printf("number of buildings: %d\n\n", number_buildings);   // expected: 1443

    printf("1. \n id: %d \n capacity: %d \n style: %f \n\n",
        building_list[0].id, building_list[0].capacity, building_list[0].style);
    printf("181. \n id: %d \n capacity: %d \n style: %f \n\n",
        building_list[180].id, building_list[180].capacity, building_list[180].style);

    // 2. Areas
    int number_areas = read_area(area_list);
    printf("number of areas: %d\n\n", number_areas);           // expected: 18

    printf("1. \n id_2022: %d \n pop: %d \n building: \n\n",
        area_list[0].id_2022, area_list[0].population);
    printf("building: %d \n\n", area_list[0].house_ids[30]);

    printf("5. \n id_2022: %d \n pop: %d \n building ids: \n\n",
        area_list[4].id_2022, area_list[4].population);

    
    // 3. Neighbors structured by AI
    read_neighbors(building_list, number_buildings);

    int neighbors_building_2 = building_list[1].nb_neighbors;       //test to see if neighbors_building works
    printf("building 2: %d neighbors\n\n", neighbors_building_2);   // expected: 3

    // 4. Population
    double distribution[5* MAX_Area];
    read_distribution("../data/distribution.csv", distribution);

    number_agents = setup(distribution, area_list, number_areas, building_list, agent_list);
    printf("number of agents: %d\n\n", number_agents);

    // 5. Dissonance test on the first agent
    struct household first_agent = agent_list[0];
    int house_index = first_agent.housing_id - 1;
    struct building first_house = building_list[house_index];

    double D = dissonance_total(first_agent, first_house);
    printf("agent 0: ethnicity %d, house %d, D = %f\n\n",
        first_agent.ethnicity, first_agent.housing_id, D);       // expected: between 0 and 1

    return 0;
}


