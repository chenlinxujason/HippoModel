clear; clc; close all;

%% DG scale500 NM ablation comparison figure
% Figure layout:
% Left column: total loss, spanning rows 1-3
% Right column:
%   subplot(3,2,2): firing-rate loss
%   subplot(3,2,4): correlation loss
%   subplot(3,2,6): oscillation loss = beta loss + gamma loss

baseDir = '~/CARLsim/projects/largescalemodel';

methodLabels = {'Standard NM', 'NM + Phys-I', 'NM + Phys-O', 'NM + Phys-O+I'};
lineStyles   = {'k.-', 'b.-', 'r.-', 'g.-'};

%% File names
nmFiles = { ...
    'nelder_mead_output(DG,scale500)_standard.txt', ...
    'nelder_mead_output(DG,scale500)_phy_I.txt', ...
    'nelder_mead_output(DG,scale500)_phy_O.txt', ...
    'nelder_mead_output(DG,scale500)_phy_I+O.txt' ...
};

frFiles = { ...
    'DG_FR_and_Error(scale500)_standard.txt', ...
    'DG_FR_and_Error(scale500)_phy_I.txt', ...
    'DG_FR_and_Error(scale500)_phy_O.txt', ...
    'DG_FR_and_Error(scale500)_phy_I+O.txt' ...
};

corrFiles = { ...
    'DG_Corr_and_Error(scale500)_standard.txt', ...
    'DG_Corr_and_Error(scale500)_phy_I.txt', ...
    'DG_Corr_and_Error(scale500)_phy_O.txt', ...
    'DG_Corr_and_Error(scale500)_phy_I+O.txt' ...
};

betaFiles = { ...
    'DG_betaR_and_Error(scale500)_standard.txt', ...
    'DG_betaR_and_Error(scale500)_phy_I.txt', ...
    'DG_betaR_and_Error(scale500)_phy_O.txt', ...
    'DG_betaR_and_Error(scale500)_phy_I+O.txt' ...
};

gammaFiles = { ...
    'DG_gammaR_and_Error(scale500)_standard.txt', ...
    'DG_gammaR_and_Error(scale500)_phy_I.txt', ...
    'DG_gammaR_and_Error(scale500)_phy_O.txt', ...
    'DG_gammaR_and_Error(scale500)_phy_I+O.txt' ...
};

%% Load and extract data
nMethods = numel(methodLabels);

totalLossData = cell(nMethods, 1);
frLossData    = cell(nMethods, 1);
corrLossData  = cell(nMethods, 1);
oscLossData   = cell(nMethods, 1);

for i = 1:nMethods
    %% Total loss
    % col 1 = iteration
    % col 2 = total loss percentage
    nmData = readmatrix(resolveFile(baseDir, nmFiles{i}));
    nmData = keepOnlyFirstIterationOne(nmData);

    validateNumCols(nmData, 2, nmFiles{i});

    totalLossData{i}.iteration = nmData(:, 1);
    totalLossData{i}.loss      = nmData(:, 2);

    %% Firing-rate loss
    % col 1 = iteration
    % last 8 columns = DG neuron-type percentage errors
    frData = readmatrix(resolveFile(baseDir, frFiles{i}));
    frData = keepOnlyFirstIterationOne(frData);

    validateNumCols(frData, 9, frFiles{i});

    frErrCols = frData(:, end-7:end);

    frLossData{i}.iteration = frData(:, 1);
    frLossData{i}.loss      = mean(frErrCols, 2, 'omitnan');

    %% Correlation loss
    % col 1 = iteration
    % col 3 = correlation percentage error
    corrData = readmatrix(resolveFile(baseDir, corrFiles{i}));
    corrData = keepOnlyFirstIterationOne(corrData);

    validateNumCols(corrData, 3, corrFiles{i});

    corrLossData{i}.iteration = corrData(:, 1);
    corrLossData{i}.loss      = corrData(:, 3);

    %% Oscillation loss
    % beta file:
    %   col 1 = iteration
    %   col 3 = beta percentage error
    %
    % gamma file:
    %   col 1 = iteration
    %   col 3 = gamma percentage error
    %
    % oscillation loss = beta percentage error + gamma percentage error

    betaData = readmatrix(resolveFile(baseDir, betaFiles{i}));
    betaData = keepOnlyFirstIterationOne(betaData);

    gammaData = readmatrix(resolveFile(baseDir, gammaFiles{i}));
    gammaData = keepOnlyFirstIterationOne(gammaData);

    validateNumCols(betaData, 3, betaFiles{i});
    validateNumCols(gammaData, 3, gammaFiles{i});

    [oscIter, oscLoss] = sumLossByIteration( ...
        betaData(:, 1), betaData(:, 3), ...
        gammaData(:, 1), gammaData(:, 3), ...
        betaFiles{i}, gammaFiles{i});

    oscLossData{i}.iteration = oscIter;
    oscLossData{i}.loss      = oscLoss;
end

%% Plot
fig = figure('Color', 'w', 'Position', [100, 100, 1200, 800]);

% Total loss: large left panel
subplot(3, 2, [1 3 5]);
plotLossPanel(totalLossData, methodLabels, lineStyles);
title('Total Loss');
ylabel('Combined Loss (%)');
xlim([0, 260]);

% Firing-rate loss
subplot(3, 2, 2);
plotLossPanel(frLossData, methodLabels, lineStyles);
title('Firing-Rate Loss');
ylabel('Mean FR Error (%)');
xlim([0, 260]);
ylim([0,200]);

% Correlation loss
subplot(3, 2, 4);
plotLossPanel(corrLossData, methodLabels, lineStyles);
title('Correlation Loss');
ylabel('Correlation Error (%)');
xlim([0, 260]);
ylim([0,200]);

% Oscillation loss
subplot(3, 2, 6);
plotLossPanel(oscLossData, methodLabels, lineStyles);
title('Oscillation Loss');
ylabel('Beta + Gamma Error Sum (%)');
xlim([0, 260]);
ylim([0,200]);

sgtitle('Ablation Study of Physiologically-Informed Nelder-Mead Method', ...
    'FontSize', 16, ...
    'FontWeight', 'bold');

%% Optional save
% exportgraphics(fig, fullfile(baseDir, 'DG_scale500_loss_comparison.png'), 'Resolution', 300);
% savefig(fig, fullfile(baseDir, 'DG_scale500_loss_comparison.fig'));

%% Local functions
function cleanData = keepOnlyFirstIterationOne(data)
    % Keep the first row with iteration == 1 and remove later repeated
    % iteration-1 rows from the initial simplex.
    if isempty(data)
        cleanData = data;
        return;
    end

    iter = data(:, 1);
    keepMask = true(size(iter));

    idxIter1 = find(iter == 1);
    if numel(idxIter1) > 1
        keepMask(idxIter1(2:end)) = false;
    end

    cleanData = data(keepMask, :);
end

function filePath = resolveFile(baseDir, fileName)
    % Resolve files robustly. If the exact file name does not exist,
    % also try the same name without/with ".txt".
    exactPath = fullfile(baseDir, fileName);

    if isfile(exactPath)
        filePath = exactPath;
        return;
    end

    [folderPart, namePart, extPart] = fileparts(exactPath);

    if isempty(extPart)
        txtPath = fullfile(folderPart, [namePart, '.txt']);
        if isfile(txtPath)
            filePath = txtPath;
            return;
        end
    else
        noExtPath = fullfile(folderPart, namePart);
        if isfile(noExtPath)
            filePath = noExtPath;
            return;
        end
    end

    error('File not found: %s', exactPath);
end

function validateNumCols(data, minCols, fileName)
    % Make error messages explicit when a log file has an unexpected format.
    if isempty(data)
        error('File is empty or could not be read correctly: %s', fileName);
    end

    if size(data, 2) < minCols
        error('File %s has %d columns, but at least %d columns are required.', ...
            fileName, size(data, 2), minCols);
    end
end

function [iterOut, lossSum] = sumLossByIteration(iterA, lossA, iterB, lossB, fileA, fileB)
    % Sum two loss traces. If iterations match exactly, sum row-by-row.
    % Otherwise, align by common iteration values.

    if numel(iterA) == numel(iterB) && all(iterA == iterB)
        iterOut = iterA;
        lossSum = lossA + lossB;
        return;
    end

    [iterOut, idxA, idxB] = intersect(iterA, iterB, 'stable');

    if isempty(iterOut)
        error('No common iterations found between files:\n  %s\n  %s', fileA, fileB);
    end

    warning(['Iteration mismatch between files:\n  %s\n  %s\n', ...
             'Using only common iterations for beta + gamma oscillation loss.'], ...
             fileA, fileB);

    lossSum = lossA(idxA) + lossB(idxB);
end

function plotLossPanel(lossData, methodLabels, lineStyles)
    hold on;

    for k = 1:numel(lossData)
        y = lossData{k}.loss;
        x = lossData{k}.iteration;

        plot(x, y, lineStyles{k}, ...
            'LineWidth', 1.2, ...
            'MarkerSize', 8, ...
            'DisplayName', methodLabels{k});
    end

    hold off;
    box on;
    legend('Location', 'best');
    set(gca, 'FontSize', 12);
end