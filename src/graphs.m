
% Calibration: 1955-1995

folder = "RawdataFigure1";
pathtofiles= fullfile(fileparts(pwd), 'results', 'calibration');
distribution_files = dir(fullfile(folder, "*distribution.csv"));
arab_share_files = dir(fullfile(folder, "*arab_share.csv"));
l_d=length(distribution_files);
l_a=length(arab_share_files);

for i = 1:l_a
    filename = fullfile(folder, csvfiles(i).name);
    name{i}=fullfile(csvfiles(i).name)
    data = readmatrix(filename, "NumHeaderLines", 1);

    arab_share=data(:,2);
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

% tiledlayout(4,3)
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
k_10=-k_10
k=k_10*log(10);

% Compare coefficient values against provided values.
provided_values = readmatrix("PlotdataFigure1.csv", "NumHeaderLines", 1);
k_10_provided= provided_values(:,5)

moy_diff=mean(k_10-k_10_provided)

%the values are very similar