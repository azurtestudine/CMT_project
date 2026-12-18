# Study of an entity-based model for urban residential dynamics 
The goal of the program is to simulate the residential segregation in the Yaffo quarter using an entity-based model. Benenson, Omer & Hatna (2002) [1] showed that an entity-based extension of Schelling's model reproduces Yaffo's residential dynamics between 1955 and 1995. In their model, households of three groups (Jews, Muslim Arabs and Christian Arabs) move between buildings of the city, and react to their neighbors and to the architectural style of their building. We reimplement the Yaffo model on the real building layer and recalibrate it on the 1955–1995 period. We then run two different scenarios from the real 1995 distribution to 2022 and compare the total Arab share and the Arab share per statistical area with the 2022 census. 

## Program description
### Input files  
| File                              | description |
| --------                          | ------- |
| arab_share                        |Measures of the Arab population share in the Yaffo area per year.    |
| BasicBuildingsShp_attributs       |List of buildings, their style, capacity and model region.     |
| distribution_1955                 |The ethnic share of the year 1955 per statistical area used to setup simulations.|
| distribution_1995                 |The ethnic share of the year 1995 per statistical area used to setup simulations.|
| Neighborhoods.csv                 |List of buildings and their neighboring buildings per id.     |
| yaffo_zones_final.csv             |File containing per statistical area, the ancient, actual ids, number and id of buildings as well as the total numbers of dwellings. It includes our calculations and estimation for population shares in 2022.   |

### Output files
The "calibration" and "simulation" folders store the raw results for each run, whereas the "combined" folder stores the processed files from the previous folders.
 
In the "calibration" and "simulation" folders:
* `arab_share` files refer to the Arab population and agent share of every run, per iteration.
* `results_N_distribution_X` files refer to the distribution in the year X for the Nth run. Files in the "combined" folder follow the same notation with minor changes.
 
In the "combined" folder, for each scenario:
* `scenario_distribution` files contain the assembled distribution per statistical area with additional information, such as maximum or minimum shares.
* `scenario_arab_share` files contain the Arab share, in agent and population per year, with additional statistical information.
 
The "figures" folder contains all the graphs used to describe our simulation.  

### Report
The report in .pdf format is available in `docs/report.pdf`. 

## Running the program
### Dependencies 
|Component|Ubuntu 26.04.1 LTS (64-bit)|Ubuntu 20.04.6|
|-|-|-|
|Compiler|GCC 15.2.0 |GCC 9.4.0|
|C standard|C23 |C17 |
|MATLAB|R2026b|R2021b|
|MATLAB toolboxes|None|None|

### Build 
The C files are built with GCC during the execution of the shell script. 
### Execute  
After changing the directory to the location of the project, the file needs to be granted execution permission. 

```bash
cd /path/CMT_project/bin
chmod +x run.sh
```

Then, the program can be executed using:

```bash
./run.sh
```
The shell script empties previous results, compiles the C code and runs every scenario. Finally, it runs `combine_results.m` and `graphs.m` with MATLAB. 

### Contributors 
* Elena Fugazza
* Nolan Berger


## Acknowledgments
We thank Dr. Erez Hatna for answering our questions about the Yaffo model and for sharing
details of the original model via emails. He has provided us with multiple documents, specifically
the whole study PDF and the different files about each house’s ID, nature, capacity as well as
.cpg, .shp and .dbf files that have helped us visualize each polygon and building in QGIS, and
from which we have extracted important information for the implementation and calibration of
our model. His help was crucial for the detailed implementation of the entity-based modeling.
Dr. Hatna has nevertheless not responded to our last email asking for details on parameters such
as L_A and 1955 distributions, which is why the latter have been estimated in our final code.

### Data sources  
| File                              | Source |
| --------                          | ------- |
| arab_share,  yaffo_zones_final.csv|ICBS 2022 census [2], citypopulation.de [3] and [1] |
| BasicBuildingsShp_attributs.csv, Neighborhoods.csv  | Dr. Erez Hatna|
| distribution_1955                 |[1]|
| distribution_1995                 |[1]|
 
[1] Benenson, I., Omer, I. and Hatna, E. (2002). Entity-Based Modeling of Urban Residential
Dynamics: The Case of Yaffo, Tel Aviv. Environment and Planning B: Planning and Design, 29(4), 491–512.
 
[2] Central Bureau of Statistics (Israel), 2022 Census Data – Geographic unit, https://census.cbs.gov.il/en/geographic-area (accessed 18 December 2026).
 
[3] City Population, https://citypopulation.de (accessed 18 December 2026).

Data sources are also documented in the report.

### Code 
We used two large language models, Claude (Anthropic) and Lumo (Proton), as tools to help us gain efficiency, debug and correct parts in our code. 
* For measurement calculations, we have found and given AI all the formulas and methods to calculate the possible Arab share range in each statistical area. 
* For the code itself, AI has made the prompt of "File reading", the shell script and strongly guided us through "3.2.2 Step 2: Estimating the attractiveness Q(D) of vacancies". 
* LLMs have moreover helped us choose the parameters that fit our model inputs best for the additional 1995--2022 simulation. 

We reviewed and understood all the code.


### Maps (QGIS)
The colour plates of the report were made in QGIS (not generated by the code), using, for each statistical area, the observed Arab fraction in 2022 (arab_min × 0.15 + arab_max × 0.85, from data/yaffo_zones_final.csv) and the simulated one (mean over the runs of the paper scenario, from results/combined/paper_1995_2022_distribution.csv). In QGIS, the buildings were turned into Voronoi polygons, dissolved by statistical area (ModelRegio), clipped with a concave hull and joined with these values to colour each area. The result is Results Polygones.png.