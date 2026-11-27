
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>

// 0. base code
struct individual {
    int housing_id;
    char * ethnicity;
};

struct building {
    int id;
    int neighbors_id[10];
    int statistical_area;
    int old_statistical_area;
    int capacity;
    int actual_occupation;
    double style;
    struct individual individuals[1000];
}; 

building_list= ???
n_buildings= length(building_list);

// 1. File reading
int read_file(void) {
    FILE*f =fopen ("BasicBuildingsShp_attributs.csv", "r" )
    if (f==NULL) {
        perror("Error");
        return 1;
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
    //printf("%d houses read\n", count);
    return 0;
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
