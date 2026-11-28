
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>

#define MAX_Build 2000
#define MAX_Area 100
#define MAX_Build_ind 150  //our max is 138
#define MAX_Build_nghb 10
#define MAX_Area_build 200  //our max is 177

// 0. base code
struct individual {
    int housing_id;
    char * ethnicity;
};

struct building {
    int id;
    int neighbors_id[MAX_Build_nghb];
    int statistical_area;
    int old_statistical_area;
    int capacity;
    int actual_occupation;
    double style;
    int individual_ids[MAX_Build_ind]; 
}; 

struct area {
    int id_2022;
    int id_1995;
    int population;
    int house_ids[MAX_Area_build];
    int n_houses; 
}

//Jews, Muslims and other
int n_groups = 3;


// 1. File reading
// Function prompted by AI 
// Building data
struct building building_list[MAX_Build];
int read_building(void) {
    FILE*f =fopen ("BasicBuildingsShp_attributs.csv", "r" );
    if (f==NULL) {
        perror("Error");
        return 1;
    }

    // Lire ligne par ligne
    char buffer[256];

    // skip the header line
    if (fgets(buffer, sizeof buffer, f) == NULL) {
        fclose(f);
        return 1;   // empty file
    }

    int n = 0;
    while (fgets(buffer, sizeof buffer, f) != NULL) {
        if (n >= MAX_Build) break;   // protect our fixed-size array

        // strip the trailing newline so it never pollutes the last field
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
        n = n + 1;
    }
    // juste pour verifier le nombre de lignes quil y a mais bon 
    
    //char line[256];
    //fgets(line, sizeof line, f);          

    //int id, nature, capacity, region;
    //int count = 0;
    //while (fgets(line, sizeof line, f) != NULL) {
        //if (sscanf(line, "%d,%d,%d,%d", &id, &nature, &capacity, &region) == 4) {
            //printf("House %d: nature=%d capacity=%d region=%d\n",
                   //id, nature, capacity, region);
            //count++;
        //}
    //}
    fclose(f);
    printf("Loaded %d buildings\n", n);
    return n;
}

// Area data
struct area stat_areas[MAX_Area];
int read_areas(void) {
    FILE *f = fopen("yaffo_zones_final.csv", "r");
    if (f == NULL) {
        perror("Error");
        return 1;
    }

    // Lire ligne par ligne
    char buffer[8192];   // rows carry many house ids, they are LONG

    // skip the header line
    if (fgets(buffer, sizeof buffer, f) == NULL) {
        fclose(f);
        return 1;   // empty file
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

        stat_areas[n] = a;
        n = n + 1;
    }

    fclose(f);
    printf("Loaded %d areas\n", n);
    return n;
}

// à mettre dans le terminal 
//gcc read_csv.c -o read_csv
//./read_csv

// 2. setup

// table 
double init_distribution[n_groups*n_buildings];

void setup(distribution, map){
    srandom(time(NULL));
    //distribution is a table n x 4 of (stat. area, jew share, arab share, other share)

    for (int k=0; k<n_area; k++){
        for (int i=0; i<n_buildings; i++){
            if (building_list[i].statistical_area=distribution[4*k]){
                //randomness
                double randomDomaine = RAND_MAX + 1.0;
                double nombre = random() / randomDomaine;
                double jew_share =  ;
                arab_share, other_share;

                
            }
        }
    }
}

// 2. Model
double d= 0;
double p_0= 0.05;
double p = p_0+(1-p_0)*d;
double q = 1-p;




// Main

int main(void){
    
    //tests
    read_building();
    printf("1. \n id: %d \n capacity: %d \n style: %f \n\n",
    building_list[0].id, building_list[0].capacity, building_list[0].style);

    printf("181. \n id: %d \n capacity: %d \n style: %f \n\n",
    building_list[180].id, building_list[180].capacity, building_list[180].style);
}