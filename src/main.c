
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
