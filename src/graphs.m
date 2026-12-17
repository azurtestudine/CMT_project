%-----------------------------------------------------------------------------------------------
% Graphs from the combined files (run combine_results.m first!)
%-----------------------------------------------------------------------------------------------
%   1. arab share over time: calibration, then the three 1995-2022 scenarios
%   2. difference per zone: model - reference (paper AA2 in 1995, census in 2022), only for s = 1, 2
% Every graph is saved as a PNG in results/figures

combined_folder = fullfile(fileparts(pwd), 'results', 'combined');
data_folder     = fullfile(fileparts(pwd), 'data');
figure_folder   = fullfile(fileparts(pwd), 'results', 'figures');   % folder for the PNG files
if ~exist(figure_folder, 'dir')
    mkdir(figure_folder);
end

%-----------------------------------------------------------------------------------------------
% Yafo measured population's data
%-----------------------------------------------------------------------------------------------
yaffo_data = readmatrix(fullfile(data_folder, "yaffo_zones_final.csv"), "NumHeaderLines", 1);
yaffo_zones = yaffo_data(:,1);

% Arab assimilation 2 scenario of the paper in 1995 (colour plate 4b)
aa2_zones  = [711  715  721  722  723  724  1511 1512 1513 1514 1515 1521 1522 1523 1524 1525 1526].';
aa2_values = [0.27 0.04 0.31 0.24 0.05 0.04 0.08 0.86 0.85 0.52 0.88 0.16 0.30 0.36 0.36 0.04 0.04].';
n_zones = length(aa2_zones);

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
    'calibration_1955_1995', 'calibration (AA2)',  'households', aa2_zones,   aa2_values,         'paper AA2 (1995)';
    'paper_1995_2022',       'paper parameters',   'population', yaffo_zones, real_arab_distr_22, 'census 2022';
    'real_1995_2022',        'real in-migration',  'population', yaffo_zones, real_arab_distr_22, 'census 2022'
};
n_scen = size(scenarios, 1);

blue   = [0, 0.3270, 0.610];
green  = [0.1, 0.65, 0.1];
colors = [blue; 0.7, 0.2, 0.2; 0.7, 0.55, 0.3];

fig = figure('Position', [100 100 1200 800]);
tiledlayout(2, 2)

%1. Share over time
% ----------------------------------------------------------------------------------------------------
ax_share_1 = nexttile;
name = scenarios{1, 1};
disp(" ")
disp("Scenario: " + name)

share_file = fullfile(combined_folder, name + "_arab_share.csv");
if ~isfile(share_file)
    disp("no share file")
else
    S = readtable(share_file);
    hold on
    plot(S.year, S.pop_share_mean, 'LineWidth', 1.5, 'Color', blue)
    plot(S.year, S.agent_share, '--', 'LineWidth', 1.5, 'Color', blue)       % mean of all runs
    in_period = year >= min(S.year) & year <= max(S.year);
    scatter(year(in_period), real_arab_share(in_period), 40, 'filled', MarkerFaceColor=green)   % real data
    xlabel("Time (years)",FontSize=16)
    ylabel("Arab share",FontSize=16)
    legend("population share", "agent share", "real share, population and agent", 'Location', 'northwest')
    disp("share: " + S.n_runs(1) + " runs, final arab share = " + S.pop_share_mean(end))
    hold off
end

ax_share_2 = nexttile;
hold on
legend_names = strings(0);
in_period = year >= 1995 & year <= 2022;
for s = 2:n_scen
    name = scenarios{s, 1};
    disp(" ")
    disp("Scenario: " + name)

    share_file = fullfile(combined_folder, name + "_arab_share.csv");
    if ~isfile(share_file)
        disp("no share file")
    else
        S = readtable(share_file);
        plot(S.year, S.pop_share_mean, 'Color', colors(s-1, :), 'LineWidth', 1.5)
        legend_names(end+1) = scenarios{s, 2};
        disp("share: " + S.n_runs(1) + " runs, final arab share = " + S.pop_share_mean(end))
    end
end
scatter(year(in_period), real_arab_share(in_period), 40, 'filled', MarkerFaceColor=green)   % real data
xlabel("Time (years)",FontSize=16)
ylabel("Arab population share",FontSize=16)
legend([legend_names, "real population share"], 'Location', 'northwest')
hold off

exportgraphics(ax_share_1, fullfile(figure_folder, "share_calibration_1955_1995.png"), 'Resolution', 300)
exportgraphics(ax_share_2, fullfile(figure_folder, "share_scenarios_1995_2022.png"), 'Resolution', 300)


%2. Share per zone
% ----------------------------------------------------------------------------------------------------
for s = 1:2
    name      = scenarios{s, 1};
    unit      = scenarios{s, 3};
    ref_zones = scenarios{s, 4};
    ref_value = scenarios{s, 5};
    ref_name  = scenarios{s, 6};
    zone_file = fullfile(combined_folder, name + "_distribution.csv");

    if ~isfile(zone_file)
        disp("no zone file")
        nexttile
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
    ax = nexttile;
    bar(x, difference, 'FaceColor', [0, 0.4470, 0.7410])   % bars have no "Color" property
    axis([0 n_zones+1 -0.6 0.6])
    xticks(x)
    xticklabels(zones)
    xlabel("2022 Statistical area",FontSize=16)
    ylabel("Model - " + ref_name, FontSize=16)
    
    valid = ~isnan(difference);
    rmse = sqrt(mean(difference(valid).^2));
    text(ax, 0.06, 0.15, sprintf('RMSE = %.3f', rmse), ...
        'Units', 'normalized', ...
        'VerticalAlignment', 'top', ...
        'EdgeColor', [0.3 0.3 0.3], ...
        'LineWidth', 0.3,...
        'BackgroundColor', 'w', ...
        'Margin', 5, ...
        'FontSize', 12)

    disp(name + ", zones (" + unit + "): RMSE against " + ref_name + " = " + rmse)
    exportgraphics(ax, fullfile(figure_folder, "difference_" + name + ".png"), 'Resolution', 300)
end

% the whole figure (4 graphs) in one PNG
exportgraphics(fig, fullfile(figure_folder, "all_graphs.png"), 'Resolution', 300)
