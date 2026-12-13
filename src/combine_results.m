%-----------------------------------------------------------------------------------------------
% Combine the results of all runs into one CSV file per scenario
%-----------------------------------------------------------------------------------------------
% For each scenario:
%   1. zone results (one CSV per run)          -> one CSV with mean, std, min, max per zone
%   2. arab share (all runs in the same file)  -> one CSV with mean, std, min, max per iteration
% The combined files are written in results/combined (so they are never read again as runs).

disp("Combine results")

results_folder = fullfile(fileparts(pwd), 'results');
output_folder  = fullfile(results_folder, 'combined');
if ~exist(output_folder, 'dir')
    mkdir(output_folder);
end

% one line per scenario:
% {subfolder, pattern of the zone files, name (or pattern) of the arab share file, start year, name of the output}
% (a scenario without files is skipped)
scenarios = {
    'calibration', 'results_*_distribution_1995.csv',         'arab_share.csv',             1955, 'calibration_1955_1995';
    'simulation',  'results_*_paper_distribution_2022.csv',   'paper_arab_share_2022.csv',  1995, 'paper_1995_2022';
    'simulation',  'results_*_real_distribution_2022.csv',    'real_arab_share_2022.csv',   1995, 'real_1995_2022';
    'simulation',  'results_*_real_z_distribution_2022.csv',  'real_z_arab_share_2022.csv', 1995, 'real_z_1995_2022';
};

for s = 1:size(scenarios, 1)

    folder     = fullfile(results_folder, scenarios{s, 1});
    zone_files = dir(fullfile(folder, scenarios{s, 2}));
    share_list = dir(fullfile(folder, scenarios{s, 3}));
    start_year = scenarios{s, 4};
    name       = scenarios{s, 5};

    disp(" ")
    disp("Scenario: " + name)

    %1. Zones: one line per zone, statistics over all runs
    n_runs = length(zone_files);
    if n_runs == 0
        disp("no zone files")
    else
        first   = readtable(fullfile(folder, zone_files(1).name));
        n_zones = height(first);

        households = zeros(n_zones, n_runs);
        arab_hh    = zeros(n_zones, n_runs);   % arab fraction in households
        arab_pop   = zeros(n_zones, n_runs);   % arab fraction in persons

        for i = 1:n_runs
            T = readtable(fullfile(folder, zone_files(i).name));
            households(:, i) = T.households;
            arab_hh(:, i)    = T.arab_fraction_households;
            arab_pop(:, i)   = T.arab_fraction_population;
        end

        zones = table(first.zone_2022, ...
                      mean(households, 2), ...
                      mean(arab_hh, 2), ...
                      mean(arab_pop, 2), std(arab_pop, 0, 2), min(arab_pop, [], 2), max(arab_pop, [], 2), ...
                      repmat(n_runs, n_zones, 1), ...
                      'VariableNames', {'zone_2022', 'households_mean', 'arab_households_mean', ...
                                        'arab_population_mean', 'arab_population_std', ...
                                        'arab_population_min', 'arab_population_max','n_runs'});

        writetable(zones, fullfile(output_folder, name + "_distribution.csv"));
        disp(n_runs + " zone files combined")
    end

    %2. Arab share: one line per iteration, statistics over all runs
    if isempty(share_list)
        disp("no share file")
    else
        share_file = fullfile(folder, share_list(1).name);
        data       = readmatrix(share_file, "NumHeaderLines", 1);   % columns: iteration, arab_share, agent_share
        iterations = unique(data(:, 1));                            % 0, 1, ..., N_steps
        n_it       = length(iterations);

        share = zeros(n_it, 8);
        for k = 1:n_it
            rows   = data(:, 1) == iterations(k);              % this iteration, all runs
            values = data(rows, 2);
            agents = data(rows, 3);
            share(k, :) = [iterations(k), start_year + iterations(k), ...
                mean(values), std(values), min(values), max(values), ...
                mean(agents), length(values)];
        end

        share = array2table(share, 'VariableNames', {'iteration', 'year', 'pop_share_mean', ...
            'pop_share_std', 'pop_share_min', ...
            'pop_share_max', 'agent_share', 'n_runs'});

        writetable(share, fullfile(output_folder, name + "_arab_share.csv"));
        disp(n_it + " iterations combined, " + share.n_runs(1) + " runs")
    end
end
