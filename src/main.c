
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>

struct individual {
    int housing_id;
    char * ethnicity;
};

struct inhabitants {
    int housing_id;
    struct individual; //list of individuals
};

struct building {
    int id;
    int statistical_area;
    int old_statistical_area;
    int capacity;
    double style;
    struct * inhabitants;
}; 

n_polygon= length(building_list)
map= n_polygons;

void setup(init_distribution, map){
    for (int i=0; i<n_polygones; i++){

    }
}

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
