/*
This files reads the input files of data/. (buildings, neighbours, areas, initial
distributions) and writes the result files of results/.
*/

#include "common.h"

// 1. File reading
// Function prompted by AI (Claude,Anthropic)

// Building data
struct building building_list[MAX_BUILD];
int read_building(struct building * building_list) {
    FILE*f =fopen ("../data/BasicBuildingsShp_attributs.csv", "r" ); //reads id, style, capacity, area
    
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
        memset(&b, 0, sizeof b);      
        b.actual_occupation = 0;

        char *token = strtok(buffer, ",");
        if (token == NULL) continue;   
        b.id = atoi(token);

        token = strtok(NULL, ",");
        b.style = 1 - atof(token); // because the number associated to each style is inverted in the paper and data (see report)    
        token = strtok(NULL, ",");
        b.capacity = atoi(token);

        token = strtok(NULL, ",");
        b.statistical_area = atoi(token);

        building_list[n] = b;
        n += 1;
    }

    fclose(f);
    return n; //number of buildings read
}

// Neighbors data    
int read_neighbors(struct building * building_list, int number_buildings){
    FILE*f =fopen ("../data/Neighborhoods.csv", "r" ); // reads ids of each building's neighbors
    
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
            continue;   
        }

        // next numbers: list of neighbors
        token = strtok (NULL, ",");
        while (token != NULL && building_list[index].nb_neighbors < MAX_BUILD_NGHB) {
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
struct area area_list[MAX_AREA];
int read_area(struct area * area_list) {
    FILE *f = fopen("../data/yaffo_zones_final.csv", "r");  //reads ids, 2022 population and buildings of each area 
    if (f == NULL) {
        perror("Error");
        return -1;
    }

    char buffer[8192];   

    if (fgets(buffer, sizeof buffer, f) == NULL) {
        fclose(f);
        return -1;   
    }

    int n = 0;
    while (fgets(buffer, sizeof buffer, f) != NULL) {
        if (n >= MAX_AREA) break;

        buffer[strcspn(buffer, "\r\n")] = '\0';

        struct area a;
        memset(&a, 0, sizeof a);

        char *token = strtok(buffer, ",");
        if (token == NULL) continue;  
        a.id_2022 = atoi(token);

        token = strtok(NULL, ",");
        a.id_1995 = atoi(token);       

        token = strtok(NULL, ",");    
        token = strtok(NULL, ",");
        a.population = atoi(token);

        // skip the 19 fixed columns between pop and house_id 
        for (int k = 0; k < 19; k += 1) {
            token = strtok(NULL, ",");
            if (token == NULL) break;
        }

        a.n_houses = 0;
        while ((token = strtok(NULL, ",")) != NULL) {
            if (a.n_houses >= MAX_AREA_BUILD) break;   
            a.house_ids[a.n_houses] = atoi(token);
            a.n_houses += 1;
        }
        area_list[n] = a;
        n += 1;
    }

    fclose(f);
    printf("Loaded %d areas\n", n);
    return n;
}

int read_distribution(const char *filename, double *dist) { //reads an initial distribution (zone and jew, muslim, christian and other share)
    FILE *f = fopen(filename, "r");
    if (f == NULL) {
        perror("Error");
        return -1;
    }

    char buffer[1024];

    if (fgets(buffer, sizeof buffer, f) == NULL) {
        fclose(f);
        return -1;  
    }

    int n = 0;
    while (fgets(buffer, sizeof buffer, f) != NULL) {
        if (n >= MAX_AREA) break;

        buffer[strcspn(buffer, "\r\n")] = '\0';

        char *token = strtok(buffer, ",");
   
        if (token == NULL || *token == '\0') continue;

        dist[5*n + 0] = (double)atoi(token);   

        token = strtok(NULL, ",");
        dist[5*n + 1] = atof(token);           // jew
        token = strtok(NULL, ",");
        dist[5*n + 2] = atof(token);           // muslim
        token = strtok(NULL, ",");
        dist[5*n + 3] = atof(token);           // christ
        token = strtok(NULL, ",");
        dist[5*n + 4] = atof(token);           // other

        n += 1;
    }

    fclose(f);
    printf("Loaded %d distribution rows\n", n);
    return n;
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
                    number_J += 1;
                }
                if (agent_list[id].ethnicity == Am) {
                    number_M += 1;
                }
                if (agent_list[id].ethnicity == Ac) {
                    number_C += 1;
                }
                i += 1;
            }
            j += 1;
        }

        int total = number_J + number_M + number_C;
        double arab_households = 0.0;
        double arab_population = 0.0;
        if (total > 0) {
            arab_households = (double)(number_M + number_C) / total;
            
            double persons_J = number_J * SIZE_JEW;
            double persons_A = number_M * SIZE_MUSLIM + number_C * SIZE_CHRISTIAN;
            arab_population = persons_A / (persons_J + persons_A);
        }

        fprintf(f, "%d,%d,%d,%d,%d,%f,%f\n", area_list[k].id_2022, total,
                number_J, number_M, number_C, arab_households, arab_population);
        k += 1;
    }

    fclose(f);
}

void next_results_path(char *results_path, int size, const char *results_folder, const char *results_name) {
    int run = 1;
    while (1) {
        snprintf(results_path, size, "%s/results_%d_%s.csv", results_folder, run, results_name);
        FILE *f = fopen(results_path, "r");   
        if (f == NULL) {
            return;   
        }
        fclose(f);   
        run += 1;
    }
}
