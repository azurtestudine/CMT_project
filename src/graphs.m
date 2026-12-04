%-----------------------------------------------------------------------------------------------
% Calibration: 1955-1995
%-----------------------------------------------------------------------------------------------

%pathtofiles= fullfile(fileparts(pwd), 'results', 'calibration');
folder=fullfile(fileparts(pwd),'results', 'calibration');
arab_share_file = dir(fullfile(folder, "*arab_share.csv"));
distribution_files = dir(fullfile(folder, "*distribution.csv"));
n_runs=length(distribution_files); 

% runs are total model runs, and iterations are equivalent to time passing,
% for each run

%1. Share
data = readmatrix(arab_share_file, "NumHeaderLines", 1);
n_iteration= size(data, 2)/n_runs;

arab_share=zeros(n,1);
for i = 1:l_a
    arab_share= arab_share + data(1+40*i:40+40*i,2);
end
arab_share=arab_share/n_runs;

%creating x
x = 1:n_iteration.' +1954;

%plotting
scatter(x, arab_share)
title("Arab share over time");
xlabel("time (years)");
ylabel("arab share")

%2. Distribution
for i = 1:n_runs
    filename = fullfile(folder, distribution_files(i).name);
    data = readmatrix(filename, "NumHeaderLines", 1);

    CT=data(:,2);
    Inactivation=data(:,3);
    Y=-Inactivation;
end




%-----------------------------------------------------------------------------------------------
% Simulation: 1995-2022
%-----------------------------------------------------------------------------------------------

folder = "simulation";
pathtofiles= fullfile(fileparts(pwd), 'results', 'simulation');
distribution_files = dir(fullfile(folder, "*distribution.csv"));
arab_share_file = dir(fullfile(folder, "*arab_share.csv"));
n_runs=length(distribution_files); 

data = readmatrix(filename, "NumHeaderLines", 1);
n_iteration= size(data, 2)/n_runs;
% runs are total model runs, and iterations are equivalent to time passing,
% for each run

arab_share=zeros(n,1);
for i = 1:l_a
    arab_share= arab_share + data(1+40*i:40+40*i,2);
end
arab_share=arab_share/n_runs;

%creating x
x = 1:n_iteration.' +1954;

%plotting
scatter(x, arab_share)
title(csvfiles(i).name);
xlabel("time (years)");
ylabel("arab share")

tiledlayout(4,3)
for i = 1:12
    nexttile
    
    filename = fullfile(folder, csvfiles(i).name);
    name{i}=fullfile(csvfiles(i).name)
    data = readmatrix(filename, "NumHeaderLines", 1);

    CT=data(:,2);
    Inactivation=data(:,3);
    Y=-Inactivation;
    
    %k_10 value
    b=CT\Y;
    k_10(i,1)=b;

    %Graph
    grid on ;
    scatter(CT,Y);
    line(CT,b*CT);

    %if i<12
    %    figure();
    %end

    %Graph settings
    title(csvfiles(i).name);
    xlabel("CT");
    ylabel("Inactivation")
end