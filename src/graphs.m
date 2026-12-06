%-----------------------------------------------------------------------------------------------
% Calibration: 1955-1995
%-----------------------------------------------------------------------------------------------
disp("Calibration: 1955-1995")

%pathtofiles= fullfile(fileparts(pwd), 'results', 'calibration');
folder=fullfile(fileparts(pwd),'results', 'calibration');
arab_share_file = dir(fullfile(folder, "*arab_share.csv"));
distribution_files = dir(fullfile(folder, "*distribution_1955.csv"));
n_runs=length(distribution_files)

% runs are total model runs, and iterations are equivalent to time passing,
% for each run

%1. Share
if  isempty(arab_share_file)
    disp("no share file ")
else
    data = readmatrix(fullfile(folder, arab_share_file(1).name),"NumHeaderLines", 1);
    n_iteration= max(data(:,1));
    disp("share file read with " + n_iteration +" iterations" )

    arab_share=zeros(n_iteration,1);
    for i = 1:n_runs
       arab_share= arab_share + data(1 + i*n_iteration : (i+1)*n_iteration, 2);
    end
    arab_share=arab_share/n_runs;

    %creating x
    x = 1:n_iteration.' +1954;

    %plotting
    scatter(x, arab_share)
    title("Arab share over time");
    xlabel("time (years)");
    ylabel("arab share")
end


%2. Distribution
if  isempty(distribution_files)
    disp("no distribution files")
else
    for i = 1:n_runs
        filename = fullfile(folder, distribution_files(i).name);
        data = readmatrix(filename, "NumHeaderLines", 1);
    end
end




%-----------------------------------------------------------------------------------------------
% Simulation: 1995-2022
%-----------------------------------------------------------------------------------------------
disp(" ")
disp("Simulation: 1995-2022")

folder = fullfile(fileparts(pwd), 'results', 'simulation');
distribution_files = dir(fullfile(folder, '*distribution_1995.csv'));
arab_share_file   = dir(fullfile(folder, '*arab_share.csv'));
n_runs=length(distribution_files)

%1. Share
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
    scatter(x, arab_share)
    title("Arab share over time");
    xlabel("time (years)");
    ylabel("arab share")
end


%2. Distribution
if  isempty(distribution_files)
    disp("no distribution files")
else
    for i = 1:n_runs
        filename = fullfile(folder, distribution_files(i).name);
        data = readmatrix(filename, "NumHeaderLines", 1);
    end
end