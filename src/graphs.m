%-----------------------------------------------------------------------------------------------
% Yafo measured population's data
%-----------------------------------------------------------------------------------------------

folder=fullfile(fileparts(pwd),'data');
yaffo_file = dir(fullfile(folder, "yaffo_zones_final.csv"));
yaffo_data = readmatrix(fullfile(folder, yaffo_file(1).name),"NumHeaderLines", 1);

%distributions
real_arab_distr_95= yaffo_data(:,21);
model_arab_distr_95= yaffo_data(:,22);

factor= 0.85; % the real fractions are more close to the maximum possible values
min_a= yaffo_data(:,8);
max_a= yaffo_data(:,9);
real_arab_distr_22= min_a*(1-factor)+max_a*factor;

%arab shared
folder=fullfile(fileparts(pwd),'data');
share_file = dir(fullfile(folder, "arab_share.csv"));
share_data = readmatrix(fullfile(folder, share_file(1).name),"NumHeaderLines", 1);
year=share_data(:,1);
real_arab_share=share_data(:,2);
%real_arab_share=share_data(:,2)*3.8./(share_data(:,2)*3.8+(1-share_data(:,2))*2)  % agent to pop

%-----------------------------------------------------------------------------------------------
% Calibration: 1955-1995
%-----------------------------------------------------------------------------------------------
disp("Calibration: 1955-1995")

folder=fullfile(fileparts(pwd),'results', 'calibration');
arab_share_file = dir(fullfile(folder, "*arab_share.csv"));
distribution_files = dir(fullfile(folder, "*distribution_1995.csv"));
n_runs=length(distribution_files)

% runs are total model runs, and iterations are equivalent to time passing,
% for each run

%1. Share
%1.1 our model 
tiledlayout(3,4)
nexttile
if  isempty(arab_share_file)
    disp("no share file ")
else
    data = readmatrix(fullfile(folder, arab_share_file(1).name),"NumHeaderLines", 1);
    n_iteration= size(data, 1)/n_runs;
    disp("share file read with " + n_iteration +" iterations" )

    arab_share=zeros(n_iteration,1);
    for i = 0:n_runs-1
        arab_share= arab_share + data(1 + i*n_iteration : (i+1)*n_iteration, 2);
    end
    arab_share=arab_share/n_runs;

    %creating x
    x=(1:n_iteration).' + 1954;

    %plotting
    hold on 
    plot(x, arab_share)
    xlabel("time (years)",'FontSize',25);
    ylabel("arab share", 'FontSize',25);
    scatter(year(1:4,:),real_arab_share(1:4,:))
end

%1.2 Erez's model

%1.3 Reality
scatter(year(1:4,:),real_arab_share(1:4,:))
hold off


%2. Distribution
if  isempty(distribution_files)
    disp("no distribution files")
else
    filename = fullfile(folder, distribution_files(1).name);
    data = readmatrix(filename, "NumHeaderLines", 1);
    zones= data(:,1);
    fraction_arab = data(:,7);
    for i = 2:n_runs
        filename = fullfile(folder, distribution_files(i).name);
        data = readmatrix(filename, "NumHeaderLines", 1);
        fraction_arab = fraction_arab +data(:,7);
    end
    fraction_arab = fraction_arab /n_runs;

    zones= string(zones);
    nexttile
    bar(zones, fraction_arab)
end
%3. Difference in distribution
%3.1 Erez's model
nexttile
bar(zones, fraction_arab-model_arab_distr_95)

%3.2 Reality
nexttile
bar(zones, fraction_arab-real_arab_distr_95)



%-----------------------------------------------------------------------------------------------
% Simulation: 1995-2022, paper
%-----------------------------------------------------------------------------------------------

disp(" ")
disp("Simulation: 1995-2022, paper")

folder = fullfile(fileparts(pwd), 'results', 'simulation');
distribution_files = dir(fullfile(folder, '*real_z_distribution_2022.csv'));
arab_share_file   = dir(fullfile(folder, 'real_z_arab_share_2022.csv'));
n_runs=length(distribution_files)

% runs are total model runs, and iterations are equivalent to time passing,
% for each run

%1. Share
%1.1 our model 
nexttile(9)
if  isempty(arab_share_file)
    disp("no share file ")
else
    data = readmatrix(fullfile(folder, arab_share_file(1).name),"NumHeaderLines", 1);
    n_iteration= max(data(:,1))+1;
    disp("share file read with " + n_iteration +" iterations" )

    arab_share=zeros(n_iteration,1);
    for i = 0:n_runs-1
        arab_share= arab_share + data(1 + i*n_iteration : (i+1)*n_iteration, 2);
    end
    arab_share=arab_share/n_runs;

    %creating x
    x=(1:n_iteration).' + 1994;   % simulation starts in 1995

    %plotting
    hold on 
    plot(x, arab_share)
    xlabel("time (years)",'FontSize',25);
    ylabel("arab share", 'FontSize',25);
    % real data after 1995: adjust the index if your census rows differ
    scatter(year(5:end,:),real_arab_share(5:end,:))
end

%1.2 Reality
scatter(year(5:end,:),real_arab_share(5:end,:))
hold off


%2. Distribution
if  isempty(distribution_files)
    disp("no distribution files")
else
    filename = fullfile(folder, distribution_files(1).name);
    data = readmatrix(filename, "NumHeaderLines", 1);
    zones= data(:,1);
    fraction_arab = data(:,7);
    for i = 2:n_runs
        filename = fullfile(folder, distribution_files(i).name);
        data = readmatrix(filename, "NumHeaderLines", 1);
        fraction_arab = fraction_arab +data(:,7);
    end
    fraction_arab = fraction_arab /n_runs;

    zones= string(zones);
    nexttile(10)
    bar(zones, fraction_arab)
end

%3. Difference in distribution - reality
nexttile(12)
bar(zones, fraction_arab-real_arab_distr_22)

% runs are total model runs, and iterations are equivalent to time passing,
% for each run

%-----------------------------------------------------------------------------------------------
% Simulation: 1995-2022
%-----------------------------------------------------------------------------------------------
disp(" ")
disp("Simulation: 1995-2022")

folder = fullfile(fileparts(pwd), 'results', 'simulation');
distribution_files = dir(fullfile(folder, '*paper_distribution_2022.csv'));
arab_share_file   = dir(fullfile(folder, 'paper_arab_share_2022.csv'));
n_runs=length(distribution_files)

% runs are total model runs, and iterations are equivalent to time passing,
% for each run

%1. Share
%1.1 our model 
nexttile(5)
if  isempty(arab_share_file)
    disp("no share file ")
else
    data = readmatrix(fullfile(folder, arab_share_file(1).name),"NumHeaderLines", 1);
    n_iteration= max(data(:,1))+1;
    disp("share file read with " + n_iteration +" iterations" )

    arab_share=zeros(n_iteration,1);
    for i = 0:n_runs-1
        arab_share= arab_share + data(1 + i*n_iteration : (i+1)*n_iteration, 2);
    end
    arab_share=arab_share/n_runs;

    %creating x
    x=(1:n_iteration).' + 1994;   % simulation starts in 1995

    %plotting
    hold on 
    plot(x, arab_share)
    xlabel("time (years)",'FontSize',25);
    ylabel("arab share", 'FontSize',25);
    % real data after 1995: adjust the index if your census rows differ
    scatter(year(5:end,:),real_arab_share(5:end,:))
end

%1.2 Reality
scatter(year(5:end,:),real_arab_share(5:end,:))
hold off


%2. Distribution
if  isempty(distribution_files)
    disp("no distribution files")
else
    filename = fullfile(folder, distribution_files(1).name);
    data = readmatrix(filename, "NumHeaderLines", 1);
    zones= data(:,1);
    fraction_arab = data(:,7);
    for i = 2:n_runs
        filename = fullfile(folder, distribution_files(i).name);
        data = readmatrix(filename, "NumHeaderLines", 1);
        fraction_arab = fraction_arab +data(:,7);
    end
    fraction_arab = fraction_arab /n_runs;

    zones= string(zones);
    nexttile(6)
    bar(zones, fraction_arab)
end

%3. Difference in distribution - reality
nexttile(8)
bar(zones, fraction_arab-real_arab_distr_22)

%-----------------------------------------------------------------------------------------------
% Simulation: 1995-2022, scénario z 
%-----------------------------------------------------------------------------------------------
disp(" ")
disp("Simulation: 1995-2022")

folder = fullfile(fileparts(pwd), 'results', 'simulation');
distribution_files = dir(fullfile(folder, '*real_z_distribution_2022.csv'));
arab_share_file   = dir(fullfile(folder, 'real_z_arab_share_2022.csv'));
n_runs=length(distribution_files)

% runs are total model runs, and iterations are equivalent to time passing,
% for each run

%1. Share
%1.1 our model 
nexttile(9)
if  isempty(arab_share_file)
    disp("no share file ")
else
    data = readmatrix(fullfile(folder, arab_share_file(1).name),"NumHeaderLines", 1);
    n_iteration= max(data(:,1))+1;
    disp("share file read with " + n_iteration +" iterations" )

    arab_share=zeros(n_iteration,1);
    for i = 0:n_runs-1
        arab_share= arab_share + data(1 + i*n_iteration : (i+1)*n_iteration, 2);
    end
    arab_share=arab_share/n_runs;

    %creating x
    x=(1:n_iteration).' + 1994;   % simulation starts in 1995

    %plotting
    hold on 
    plot(x, arab_share)
    xlabel("time (years)",'FontSize',25);
    ylabel("arab share", 'FontSize',25);
    % real data after 1995: adjust the index if your census rows differ
    scatter(year(5:end,:),real_arab_share(5:end,:))
end

%1.2 Reality
scatter(year(5:end,:),real_arab_share(5:end,:))
hold off


%2. Distribution
if  isempty(distribution_files)
    disp("no distribution files")
else
    filename = fullfile(folder, distribution_files(1).name);
    data = readmatrix(filename, "NumHeaderLines", 1);
    zones= data(:,1);
    fraction_arab = data(:,7);
    for i = 2:n_runs
        filename = fullfile(folder, distribution_files(i).name);
        data = readmatrix(filename, "NumHeaderLines", 1);
        fraction_arab = fraction_arab +data(:,7);
    end
    fraction_arab = fraction_arab /n_runs;

    zones= string(zones);
    nexttile(10)
    bar(zones, fraction_arab)
end

%3. Difference in distribution - reality
nexttile(12)
bar(zones, fraction_arab-real_arab_distr_22)