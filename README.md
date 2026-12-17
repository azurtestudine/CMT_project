# Study of an entity-based model for urban residential dynamics 
The goal of the program is to simulate the residential segregation in the Yaffo quarter using an entity based model.  
## Program description
### Input files  
| File                              | description |
| --------                          | ------- |
| arab_share                        |Measures of the arab population share in the yafo area per year.    |
| BasicBuildingsShp_attributs       |List of buildings, their style, capacity and model region.     |
| distribution_1955                 |The ethnic share of the year 1955 per statistical area used to setup simulations.|
| distribution_1995                 |The ethnic share of the year 1995 per statistical area used to setup simulations.|
| Neighborhoods.csv                 |List of buildings, their style, capacity and model region.     |
| BasicBuildingsShp_attributs.csv   |List of buildings and their neighbors buildings per id.     |
| yaffo_zones_final.csv             |File containing per statistical area, the ancient, actual ids, number and id of buildings as well as the total numbers of dwellings. It includes our calculations and estimation for population shares in 2022.   |


### Output files
The "calibration" and "simulation" folders store the raw results for each run, whereas the "combined" folder stores the processed files from the previous folders.

In the "calibration" and "simulation" folders:
* "arab_share" file refers to the mean arab population and agent share accross all runs, per iteration.
* "results_N_distribution_X" files refer to the distribution in the year X for the Nth run. Files in the "combined" folder folow the same notation with minor changes.

In the "combined" folder:
* d

In the "combined" folder:

### Report
The report in .tex format is available in "docs/". 

## Running the program
### Dependencies
Describe the operating system, programs (MATLAB/Python/C), version numbers, and external packages that need to be installed to run the program. Canonically, it should run on the SIE Linux VDI, but if you require a different configuration (e.g., more updated MATLAB version) you can state it here. 

### Build 
Describe how the C program should be compiled (using gcc or mex). The executable or shared object file can be placed in the "bin/" directory.  
### Execute  
Describe how the program should be executed. Ideally, it will be automated to one line of code in a terminal running Bash (e.g., `matlab -batch src/myscript`), with the outputs generated to "results/".  
### Contributors 
* Elena Fugazza
* Nolan Berger


## Acknowledgments
### Data sources  
Describe sources of data here.  
### Code 
We used two large language models, Claude (Anthropic) and Lumo (Proton), as tools to help us gain efficiency, debug and correct parts in our code. For measurement calculations, we have found and given AI all the formulas and methods to calculate the possible Arab share range in each statistical area. For the code itself, AI has made the prompt of "File reading" and strongly guided us through "3.2.2 Step 2: Estimating the attractiveness Q(D) of vacancies". LLMs have moreover helped us choose the parameters that fit our model inputs best for the additional 1995--2022 simulations. We reviewed and understood all the code.


### Maps (QGIS)
colour_plate_values.csv gives, for each statistical area, the observed Arab fraction in 2022 (arab_min × 0.15 + arab_max × 0.85, from data/yaffo_zones_final.csv) and the simulated one (mean over the runs of the paper scenario, from results/combined/paper_1995_2022_distribution.csv). In QGIS, the buildings were turned into Voronoi polygons, dissolved by statistical area (ModelRegio), clipped with a concave hull (enveloppe.gpkg) and joined with this CSV to colour each area. The result is Results Polygones.png.