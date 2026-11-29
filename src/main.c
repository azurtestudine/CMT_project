
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>

#define MAX_individual 100000
#define MAX_Build 2000
#define MAX_Area 100
#define MAX_Build_ind 150  //our max is 138
#define MAX_Build_nghb 10
#define MAX_Area_build 200  //our max is 177
#define n_groups 3

// 0. base code
struct individual {
    int id;
    int housing_id;
    int ethnicity; // 1 jew, 2 arab, 3 other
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
    double jew_percent;
    double arab_percent;
    double other_percent;
    int house_ids[MAX_Area_build];
    int n_houses; 
};

// 1. File reading
// Function prompted by AI 
// Building data
struct individual individual_list[MAX_individual];

struct building building_list[MAX_Build];
int read_building(struct building * building_list) {
    FILE*f =fopen ("../data/BasicBuildingsShp_attributs.csv", "r" );
    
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
        n ++;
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
struct area area_list[MAX_Area];
int read_areas(struct area * area_list) {
    FILE *f = fopen("../data/yaffo_zones_final.csv", "r");   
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
        printf("%d\n",a.n_houses);
        area_list[n] = a;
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

void removeElement(int* arr, int* size, int index) {
    if (index < 0 || index >= *size) return;
    memmove(&arr[index], &arr[index + 1], (*size - index - 1) * sizeof(int));
    (*size)--;
}

int setup(double distribution[][4],
          struct area *area_list, int n_area,
          struct building *building_list,
          struct individual *individual_list){
    srandom(time(NULL));
    int pop_tot=0;
    //distribution is a table n x 4 of (stat. area, jew share, arab share, other share)

    for (int k=0; k<n_area; k++){
        
        pop_tot+=area_list[k].population;
        int n = area_list[k].n_houses;
        int available_buildings[n];
        memcpy(available_buildings[k], area_list, n); 
        
        double jew_percent= area_list[k].jew_percent;
        double arab_percent= area_list[k].arab_percent;
        double other_percent= 100-jew_percent-arab_percent;

        for (int i=0; i<area_list[k].population; i++){
            
            n=sizeof(available_buildings);
            double randomDomaine = RAND_MAX + 1.0;
            double random_n = floor(random() / randomDomaine *n);
            int building_selected = available_buildings[n];
            building_list[building_selected].actual_occupation++; 
                building_list[]; // id=position in list
            
            if (building_list[building_selected].actual_occupation==building_list[building_selected].capacity){
                removeElement(available_buildings, n ,random_n);
            }

            struct individual ind;
            memset(&ind, 0, sizeof ind);
            ind.id = pop_tot +i; //pas sur
            ind.housing_id = building_selected;
            building_list[building_selected].individual_ids[building_list[building_selected].actual_occupation]=ind.id;

            if (i<ceil(area_list[k].population * jew_percent)){
                ind.ethnicity=1;
            }
            
            if (i<ceil(area_list[k].population * arab_percent)){
                ind.ethnicity=1;
            }

                
            individual_list[ind.id]=ind;
        }
    }

    return pop_tot;
}

// 2. Model
double d= 0;
double p_0= 0.05;
double p = p_0+(1-p_0)*d;
double q = 1-p;











// Main
int main(void){
    
    //tests
    printf("function read worked ? %d\n\n",read_building(building_list));
    printf("1. \n id: %d \n capacity: %d \n style: %f \n\n",
    building_list[0].id, building_list[0].capacity, building_list[0].style);
    printf("181. \n id: %d \n capacity: %d \n style: %f \n\n",
    building_list[180].id, building_list[180].capacity, building_list[180].style);

    printf("function read worked ? %d\n\n",read_areas(area_list));
    printf("1. \n id_2022: %d \n pop: %d \n building: \n\n",
        area_list[0].id_2022, area_list[0].population);
    printf("building: %d \n\n", area_list[0].house_ids[30]);

    printf("5. \n id_2022: %d \n pop: %d \n building ids: \n\n",
        area_list[4].id_2022, area_list[4].population);
    int i=0;
    //while (area_list[4].house_ids[i]!= 0){
        //printf("building: %d \n\n", area_list[4].house_ids[i]);
        //i++;
    //}


    return 0;
}


