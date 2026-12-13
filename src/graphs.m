%-----------------------------------------------------------------------------------------------
% Graphs from the combined files (run combine_results.m first!)
%-----------------------------------------------------------------------------------------------
% 1. arab share over time (mean of all runs) + real data, for every scenario
% 2. difference per zone: model - reference (paper AA2 in 1995, census in 2022), for s = 1, 2
% Every graph is saved as a PNG in results/figures

combined_folder = fullfile(fileparts(pwd), 'results', 'combined');
data_folder     = fullfile(fileparts(pwd), 'data');

% Unit used for the zones: 'households' or 'population'
% (the paper's zone maps fit in households, the 2022 census is in persons)
unit_calibration = 'households';
unit_simulation  = 'population';

%-----------------------------------------------------------------------------------------------
% Yafo measured population's data
%-----------------------------------------------------------------------------------------------
yaffo_data = readmatrix(fullfile(data_folder, "yaffo_zones_final.csv"), "NumHeaderLines", 1);
yaffo_zones = yaffo_data(:,1);

%distributions 1995
real_arab_distr_95 = yaffo_data(:,21);    % arab95_real (colour plate 4d)
basic_arab_distr_95 = yaffo_data(:,22);   % arab95_model (colour plate 3b, basic scenario)

% Arab assimilation 2 scenario of the paper in 1995 (colour plate 4b)
aa2_zones  = [711  715  721  722  723  724  1511 1512 1513 1514 1515 1521 1522 1523 1524 1525 1526].';
aa2_values = [0.27 0.04 0.31 0.24 0.05 0.04 0.08 0.86 0.85 0.52 0.88 0.16 0.30 0.36 0.36 0.04 0.04].';

%distribution 2022
factor = 0.85; % the real fractions are more close to the maximum possible values
min_a = yaffo_data(:,8);
max_a = yaffo_data(:,9);
real_arab_distr_22 = min_a*(1-factor) + max_a*factor;

%arab share (real)
share_data = readmatrix(fullfile(data_folder, "arab_share.csv"), "NumHeaderLines", 1);
share_data = share_data(~isnan(share_data(:,1)) & ~isnan(share_data(:,2)), :);   % remove empty rows (2008, ...)
year = share_data(:,1);
real_arab_share = share_data(:,2);

%-----------------------------------------------------------------------------------------------
% Scenarios: {name of the combined files, title, unit, reference zones, reference values, reference name}
%-----------------------------------------------------------------------------------------------
scenarios = {
    'calibration_1955_1995', 'Calibration 1955-1995 (AA2)', unit_calibration, aa2_zones,   aa2_values,         'paper AA2 (1995)';
    'paper_1995_2022',       'Simulation 1995-2022, paper', unit_simulation,  yaffo_zones, real_arab_distr_22, 'census 2022';
    'real_1995_2022',       'Simulation 1995-2022, real', unit_simulation,  yaffo_zones, real_arab_distr_22, 'census 2022';
    'real_z_1995_2022',       'Simulation 1995-2022, real z', unit_simulation,  yaffo_zones, real_arab_distr_22, 'census 2022'
};

n_scen = size(scenarios, 1);

% folder where the PNG files are saved
figure_folder = fullfile(fileparts(pwd), 'results', 'figures');
if ~exist(figure_folder, 'dir')
    mkdir(figure_folder);
end

%-----------------------------------------------------------------------------------------------
% 1. Share over time: one graph per scenario
%-----------------------------------------------------------------------------------------------
for s = 1:n_scen
    name = scenarios{s, 1};

    disp(" ")
    disp("Scenario: " + name)

    share_file = fullfile(combined_folder, name + "_arab_share.csv");
    if ~isfile(share_file)
        disp("no share file")
        continue
    end
    S = readtable(share_file);

    fig = figure('Position', [100 100 700 450]);
    hold on
    plot(S.year, S.arab_share_mean, 'LineWidth', 1.5, 'Color', [0, 0.3270, 0.610])                % mean of all runs
    in_period = year >= min(S.year) & year <= max(S.year);
    scatter(year(in_period), real_arab_share(in_period), 40, 'filled', MarkerFaceColor=[0.1, 0.65, 0.1])   % real data
    hold off
    xlabel("Time (years)", FontSize=16)
    ylabel("Arab share", FontSize=16)
    legend("model mean (" + S.n_runs(1) + " runs)", "real share", 'Location', 'northwest')
    disp("share: " + S.n_runs(1) + " runs, final arab share = " + S.arab_share_mean(end))

    exportgraphics(fig, fullfile(figure_folder, "share_" + name + ".png"), 'Resolution', 300)
end

%-----------------------------------------------------------------------------------------------
% 2. Difference per zone: only for the calibration and the paper simulation (s = 1, 2)
%-----------------------------------------------------------------------------------------------
for s = 1:2
    name      = scenarios{s, 1};   % the parameters of THIS scenario (not the last one of the loop above)
    unit      = scenarios{s, 3};
    ref_zones = scenarios{s, 4};
    ref_value = scenarios{s, 5};
    ref_name  = scenarios{s, 6};

    zone_file = fullfile(combined_folder, name + "_zones.csv");
    if ~isfile(zone_file)
        disp("no zone file for " + name)
        continue
    end
    Z = readtable(zone_file);
    if strcmp(unit, 'households')
        fraction_arab = Z.arab_households_mean;
    else
        fraction_arab = Z.arab_population_mean;
    end
    zones = string(Z.zone_2022);

    % reference values in the same order as the zones of the model
    [found, position] = ismember(Z.zone_2022, ref_zones);
    reference = nan(size(fraction_arab));
    reference(found) = ref_value(position(found));

    x = 1:length(zones);
    difference = fraction_arab - reference;

    fig = figure('Position', [100 100 700 450]);
    bar(x, difference, 'FaceColor', [0, 0.4470, 0.7410])
    xticks(x)
    xticklabels(zones)
    xlabel("2022 Statistical area", FontSize=16)
    ylabel("Model - " + ref_name, FontSize=16)

    valid = ~isnan(difference);
    rmse = sqrt(mean(difference(valid).^2));
    disp(" ")
    disp(name + ", zones (" + unit + "): RMSE against " + ref_name + " = " + rmse)
    disp("mean difference = " + mean(difference(valid)) + ", mean absolute difference = " + mean(abs(difference(valid))))

    exportgraphics(fig, fullfile(figure_folder, "difference_" + name + ".png"), 'Resolution', 300)
end
