clear; clc; close all;
initOAT;

%% CorrPSD_analysis.m
% Figure 1: DGGC raster/correlation/PSD comparison from the original script.
% Figure 2A: connection-wise log2(w^n/w^s) heatmap, split by excitatory vs inhibitory source.
% Figure 3: connection association with achieved theta/correlation metrics.
% Figure 4: removed; separate theta/correlation bar plots are replaced by Figure 3.
% Figure 5D: PCA trajectory of network-level weight changes.
%
% Notation:
%   w^s: stage-1 single-neuron optimized weight
%   w^n: stage-2 network-level optimized weight
%   log2(w^n/w^s) = log2(final scaling factor)

%% -------------------- Plot controls --------------------
alp = 0.6;
% NOTE (2026-12-06, evaluation time): This window selects the first evaluation's recording.
% The old 10000-20000 ms window covered 10 s of measurement after 10 s of settling.
% low = 10000; up = 20000;          % ms window
% Keep the values below in sync by hand with [loss.<Region>] in config/hippomodel_optimization.toml.
% DG, CA3 and CA1 all use Run_Time = 25 s and Measure_Time = 10 s.
% Recording spans 1000*Run_Time to 1000*(Run_Time+Measure_Time) ms (25000-35000 ms).
Run_Time = 25;
Measure_Time = 10;
low = 1000 * Run_Time; up = 1000 * (Run_Time + Measure_Time);   % ms window (25000-35000)
tickStep = 5000;
myTicks = low:tickStep:up;
myTickLabels_s = myTicks/1000;

sz = 5;                           % scatter marker size
title_size = 13;

%% -------------------- Load spike data for Figure 1 --------------------
locsDGGC = 'locs_DGGC.dat';

% Four DGGC datasets for Figure 1
datasetFiles = { ...
    '../results/spk_DG_GC_LowCorr_LowTheta.dat', ...
    '../results/spk_DG_GC_LowCorr_HighTheta.dat', ...
    '../results/spk_DG_GC_HighCorr_HighTheta.dat', ...
    '../results/spk_DG_GC_HIghCorr_LowTheta.dat'};

datasetTitles = { ...
    'Low Corr, Low Theta', ...
    'Low Corr, High Theta', ...
    'High Corr, High Theta', ...
    'High Corr, Low Theta'};

nCond = numel(datasetFiles);
D = struct([]);

for k = 1:nCond
    D(k).file = datasetFiles{k};
    D(k).title = datasetTitles{k};

    D(k).SR = SpikeReader(D(k).file);
    D(k).spkData = D(k).SR.readSpikes(-1);

    [D(k).Locs_x, D(k).Locs_y, ~, D(k).spkY, D(k).spkT] = ...
        AccessLocationData(locsDGGC, D(k).spkData);

    D(k).spkId = D(k).spkData(2,:) + 1;
end

%% -------------------- Pearson correlation coefficient settings --------------------
Nslice   = 20;          % 10 mm -> 20 stripes
ymin     = 0;
ymax     = 10;
edgesY   = linspace(ymin, ymax, Nslice+1);

binMS    = 5;           % BIN_MS (ms)
split_mode = 'random_loc';   % 'sequential' or 'random_loc'
K = 20;
seed = 1;

%% -------------------- PSD settings --------------------
% Match the current C++ optimization definition: theta = 4-9 Hz; reference = 1-60 Hz.
targetBand = [4 9];     % Hz
refBand    = [1 60];    % Hz

%% -------------------- Compute Figure 1 metrics for all datasets --------------------
ratio = 1;              % Downsample ratio for autocorr2d_pairwise
sres = 0.05;            % mm; 0.05 mm corresponding to 200 slices
twidth = 1500;          % half of evaluation time, ms

for k = 1:nCond
    % Restrict window
    [D(k).spkT_win, D(k).spkY_win, D(k).spkId_win] = ...
        restrict_window(D(k).spkT, D(k).spkY, D(k).spkId, low, up);

    % DV-slice zero-lag mean absolute correlation
    if strcmpi(split_mode, 'random_loc')
        [D(k).meanR, D(k).valsR] = dv_slice_corr_meanabs_zerolag( ...
            D(k).spkT_win, D(k).spkY_win, [], edgesY, binMS, ...
            K, 'random_loc_groups', seed);
    else
        [D(k).meanR, D(k).valsR] = dv_slice_corr_meanabs_zerolag( ...
            D(k).spkT_win, D(k).spkY_win, [], edgesY, binMS);
    end

    % Population time series and PSD
    [D(k).xPop, D(k).fs] = build_global_pop_timeseries( ...
        D(k).spkT_win, D(k).spkY_win, edgesY, binMS);

    [D(k).fPSD, D(k).Pxx] = compute_psd_consistent(D(k).xPop, D(k).fs);
    D(k).thetaRatio = bandpower_ratio(D(k).fPSD, D(k).Pxx, targetBand, refBand);

    % Downsampled data for 2D autocorrelation/correlation heatmap
    [~, ~, ~, D(k).spkY_down, D(k).spkT_down, D(k).spkId_down] = ...
        DownSample(locsDGGC, D(k).spkData, ratio);

    [D(k).spkT_down_win, D(k).spkY_down_win, D(k).spkId_down_win] = ...
        restrict_window(D(k).spkT_down, D(k).spkY_down, D(k).spkId_down, low, up);

    [D(k).CCd, D(k).distAxis, D(k).lagAxis] = autocorr2d_pairwise( ...
        D(k).spkT_down_win, D(k).spkY_down_win, ...
        low, up, binMS, sres, ymin, ymax, ymax, twidth);
end

% Shared color axis for all correlation heatmaps
allAbs = [];
for k = 1:nCond
    allAbs = [allAbs; abs(D(k).CCd(:))]; %#ok<AGROW>
end
allAbs = allAbs(isfinite(allAbs));
cAbs = prctile(allAbs, 99);
if isempty(cAbs) || ~isfinite(cAbs) || cAbs <= 0
    cAbs = 1e-3;
end
climAbs = [0 cAbs];

%% ==================== FIGURE 1: DGGC activity comparison ====================
fig1 = figure(1);
set(fig1, 'Name', 'Figure 1: DGGC activity comparison', ...
    'Position', [30 30 1500 1050], 'Color', 'w');

nR = 4;
nC = nCond;

% ================== Row 1: Raster ==================
for k = 1:nCond
    subplot(nR, nC, k);
    scatter(D(k).spkT_win, D(k).spkY_win, sz, 'k', 'filled');
    alpha(alp);
    title(D(k).title, 'FontSize', title_size, 'FontWeight', 'bold');
    xlabel('Time (s)');
    if k == 1
        ylabel('Dorsal-Ventral (mm)');
    end
    xlim([low up]);
    ylim([ymin ymax]);
    set(gca, 'XTick', myTicks, 'XTickLabel', myTickLabels_s);
    box on;
end

% ================== Row 2: Histogram of |corr| ==================
for k = 1:nCond
    subplot(nR, nC, nC + k);
    h = histogram(D(k).valsR, 20);
    E = h.BinEdges;
    V = h.Values;
    delete(h);
    hold on;

    xh = repelem(E, 2);
    yh = [0, repelem(V, 2), 0];

    fill(xh, yh, [0.7 0.7 0.7], 'EdgeColor', 'none');
    plot(xh, yh, 'k', 'LineWidth', 1.0);

    xlabel('|corr|');
    xlim([0 1]);
    ylim([0 30]);
    if k == 1
        ylabel('Count');
    end
    legend(sprintf('mean = %.3f', D(k).meanR), 'Location', 'best');
    box on;
end

% ================== Row 3: 2D correlation heatmap ==================
for k = 1:nCond
    subplot(nR, nC, 2*nC + k);
    imagesc(D(k).lagAxis, D(k).distAxis, abs(D(k).CCd));
    axis xy;
    caxis(climAbs);
    xlabel('Lag (ms)');
    if k == 1
        ylabel('Distance (mm)');
    end
    xlim([-300 300]);
    ylim([-3 3]);
    title('|CC|(distance, lag)', 'FontSize', 11);
    box on;

    if k == nCond
        cb = colorbar;
        cb.Label.String = '|CC|';
    end
end

% ================== Row 4: PSD ==================
for k = 1:nCond
    subplot(nR, nC, 3*nC + k);
    plot(D(k).fPSD, D(k).Pxx, 'k', 'LineWidth', 1.2);
    hold on;
    xline(targetBand(1), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.7);
    xline(targetBand(2), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.7);

    xlim([0.1 60]);
    ylim([0 0.3]);
    xlabel('Frequency (Hz)');
    if k == 1
        ylabel('Normalized PSD');
    end
    legend(sprintf('theta ratio = %.3f', D(k).thetaRatio), 'Location', 'best');
    box on;
end

%% ==================== Network-level weight-change analysis ====================
% Directory containing the four Nelder-Mead output files.
nmOutputDir = fullfile(getenv('HOME'), 'CARLsim', 'projects', 'largescalemodel');

nmFileNames = { ...
    'nelder_mead_output(DG,scale500)_lowCorr_lowTheta.txt', ...
    'nelder_mead_output(DG,scale500)_lowCorr_highTheta.txt', ...
    'nelder_mead_output(DG,scale500)_highCorr_highTheta.txt', ...
    'nelder_mead_output(DG,scale500)_highCorr_lowTheta.txt'};

nmFiles = cellfun(@(f) fullfile(nmOutputDir, f), nmFileNames, 'UniformOutput', false);

conditionLabels = { ...
    'Low Corr / Low Theta', ...
    'Low Corr / High Theta', ...
    'High Corr / High Theta', ...
    'High Corr / Low Theta'};

conditionLabelsShort = { ...
    'LowC-LowT', ...
    'LowC-HighT', ...
    'HighC-HighT', ...
    'HighC-LowT'};

% Select which row defines the final network-level solution.
% 'last'     = final logged row in each file.
% 'min_loss' = row with the lowest total loss in each file.
finalRowMode = 'last';

topN = 12;

DGConnectionNames = { ...
    ... % DGGC targets (10)
    'LEC_DGGC', 'MEC_DGGC', 'DGMC_DGGC', 'DGAAC_DGGC', 'DGBC_DGGC', 'DGBCCCK_DGGC', 'DGHICAP_DGGC', 'DGHIPP_DGGC', 'DGMOPP_DGGC', 'DGTML_DGGC', ...
    ... % DGMC targets (4)
    'DGGC_DGMC', 'DGMC_DGMC', 'DGAAC_DGMC', 'DGTML_DGMC', ...
    ... % DGAAC targets (10)
    'LEC_DGAAC', 'MEC_DGAAC', 'DGGC_DGAAC', 'DGMC_DGAAC', 'DGBC_DGAAC', 'DGBCCCK_DGAAC', 'DGHICAP_DGAAC', 'DGHIPP_DGAAC', 'DGMOPP_DGAAC', 'DGTML_DGAAC', ...
    ... % DGBC targets (10)
    'LEC_DGBC', 'MEC_DGBC', 'DGGC_DGBC', 'DGMC_DGBC', 'DGBC_DGBC', 'DGBCCCK_DGBC', 'DGHICAP_DGBC', 'DGHIPP_DGBC', 'DGMOPP_DGBC', 'DGTML_DGBC', ...
    ... % DGBCCCK targets (9)
    'LEC_DGBCCCK', 'MEC_DGBCCCK', 'DGAAC_DGBCCCK', 'DGBC_DGBCCCK', 'DGBCCCK_DGBCCCK', 'DGHICAP_DGBCCCK', 'DGHIPP_DGBCCCK', 'DGMOPP_DGBCCCK', 'DGTML_DGBCCCK', ...
    ... % DGHICAP targets (10)
    'LEC_DGHICAP', 'MEC_DGHICAP', 'DGGC_DGHICAP', 'DGMC_DGHICAP', 'DGBC_DGHICAP', 'DGBCCCK_DGHICAP', 'DGHICAP_DGHICAP', 'DGHIPP_DGHICAP', 'DGMOPP_DGHICAP', 'DGTML_DGHICAP', ...
    ... % DGHIPP targets (3)
    'DGGC_DGHIPP', 'DGMC_DGHIPP', 'DGTML_DGHIPP', ...
    ... % DGMOPP targets (5)
    'LEC_DGMOPP', 'MEC_DGMOPP', 'DGHIPP_DGMOPP', 'DGMOPP_DGMOPP', 'DGTML_DGMOPP', ...
    ... % DGTML targets (6)
    'LEC_DGTML', 'MEC_DGTML', 'DGHICAP_DGTML', 'DGHIPP_DGTML', 'DGMOPP_DGTML', 'DGTML_DGTML'};

nConn = numel(DGConnectionNames);

fileExists = cellfun(@isfile, nmFiles);
if any(~fileExists)
    missing = nmFiles(~fileExists);
    error(['Missing Nelder-Mead output file(s):\n  %s\n\n', ...
           'Expected directory:\n  %s\n\n', ...
           'Edit nmOutputDir in CorrPSD_analysis.m if the files are stored elsewhere.'], ...
           strjoin(missing, '\n  '), nmOutputDir);
end

NM = read_nm_output_files(nmFiles, nConn, finalRowMode);

finalScales = NM.finalScales;       % nCond x 67; each value = w^n / w^s
finalLoss   = NM.finalLoss(:);      % nCond x 1
finalIter   = NM.finalIter(:);      % nCond x 1

averagedScales = mean(finalScales, 1);

% DeltaFinal = safe_log2(finalScales).';    % 67 x nCond; log2(w^n/w^s)
DeltaFinal = safe_log2(finalScales ./ averagedScales).';    % 67 x nCond; log2(w^n/avg(wn))

[sourceNames, targetNames, isExcSource, eiTags] = classify_connections(DGConnectionNames);

fprintf('\n===== Network-level weight-change summary =====\n');
for k = 1:nCond
    fprintf('%-24s: selected iteration = %g, total loss = %.6g\n', ...
        conditionLabels{k}, finalIter(k), finalLoss(k));
end
fprintf('Value plotted in Figures 2-5: log2(w^n/mean_4(w^n)) = log2(final scaling factor).\n');
fprintf('================================================\n');

%% ==================== FIGURE 2A: heatmaps split by source E/I ====================
fig2 = figure(2);
set(fig2, 'Name', 'log2(wn/mean_4(w^n) heatmap by source type', ...
    'Position', [80 40 1100 1250], 'Color', 'w');

tiledlayout(2, 1, 'TileSpacing', 'compact', 'Padding', 'compact');

maxAbs = max(abs(DeltaFinal(:)), [], 'omitnan');
if isempty(maxAbs) || ~isfinite(maxAbs) || maxAbs == 0
    maxAbs = 1;
end
climDelta = [-maxAbs, maxAbs];

nexttile;
plot_weight_heatmap(DeltaFinal, DGConnectionNames, targetNames, isExcSource, true, ...
    conditionLabelsShort, climDelta, '$\log_2(w^n/mean_4(w^n))$: excitatory-source connections', false);

nexttile;
plot_weight_heatmap(DeltaFinal, DGConnectionNames, targetNames, isExcSource, false, ...
    conditionLabelsShort, climDelta, '$\log_2(w^n/mean_4(w^n))$: inhibitory-source connections', true);

colormap(fig2, blue_white_red(256));
% colormap(fig2, parula);

cb = colorbar;
cb.Layout.Tile = 'east';
cb.FontSize = 12;
cb.Label.Interpreter = 'latex';
cb.Label.String = '$\log_2(w^n/mean_4(w^n))$';
% sgtitle('Network-level weight change', 'FontWeight', 'bold', 'Interpreter', 'none');
cb.Label.FontSize = 16;
cb.Label.FontWeight = 'bold';

%% ==================== FIGURE 3: connection association with achieved theta/correlation ====================
% Goal:
%   Identify which DG connection-scaling parameters are most associated with
%   achieved theta ratio and achieved DG correlation across logged NM states.
%
% Important:
%   This is NOT an iteration-trajectory plot. The iteration logs are used only
%   as samples to fit a descriptive, regularized association model:
%       log2(w / mean_4(w^n))  ->  achieved theta ratio / achieved corr metric
%
%   Because samples from the same NM run are correlated, interpret the result
%   as exploratory pathway ranking, not causal evidence and not independent
%   machine-learning generalization.
%
% The previous behavior-space trajectory figure is kept below as commented
% code for reference, but Figure 3 now shows connection-level association.

%{
%% Previous Figure 3: theta-correlation behavior-space trajectories
% This version plotted achieved theta ratio vs. DG correlation across all
% iterations. It was visually confusing because many trajectory lines overlap.
%
% BehaviorMetrics = read_theta_corr_metric_logs( ...
%     thetaMetricFiles, ...
%     corrMetricFiles, ...
%     finalIter, ...
%     conditionLabels, ...
%     conditionLabelsShort);
%
% fig3 = figure(3);
% set(fig3, 'Name', 'Figure 3: theta-correlation behavior-space trajectories', ...
%     'Position', [130 90 1450 620], 'Color', 'w');
%
% plot_theta_corr_behavior_trajectories( ...
%     BehaviorMetrics, ...
%     conditionLabelsShort, ...
%     targetBand, ...
%     refBand, ...
%     thetaDecisionBoundary, ...
%     corrDecisionBoundary, ...
%     finalRowMode);
%}

% Metric/error logs for the four regimes. Edit these names only if your
% saved files use different capitalization or naming.
thetaMetricFileNames = { ...
    'DG_thetaR_and_Error(scale500)_lowCorr_lowTheta.txt', ...
    'DG_thetaR_and_Error(scale500)_lowCorr_highTheta.txt', ...
    'DG_thetaR_and_Error(scale500)_highCorr_highTheta.txt', ...
    'DG_thetaR_and_Error(scale500)_highCorr_lowTheta.txt'};

corrMetricFileNames = { ...
    'DG_Corr_and_Error(scale500)_lowCorr_lowTheta.txt', ...
    'DG_Corr_and_Error(scale500)_lowCorr_highTheta.txt', ...
    'DG_Corr_and_Error(scale500)_highCorr_highTheta.txt', ...
    'DG_Corr_and_Error(scale500)_highCorr_lowTheta.txt'};

thetaMetricFiles = cellfun(@(f) fullfile(nmOutputDir, f), thetaMetricFileNames, 'UniformOutput', false);
corrMetricFiles  = cellfun(@(f) fullfile(nmOutputDir, f), corrMetricFileNames,  'UniformOutput', false);

metricFiles = [thetaMetricFiles(:); corrMetricFiles(:)];
metricExists = cellfun(@isfile, metricFiles);
if any(~metricExists)
    missingMetricFiles = metricFiles(~metricExists);
    error(['Missing theta/correlation metric log file(s):\n  %s\n\n', ...
           'Expected directory:\n  %s\n\n', ...
           'Edit thetaMetricFileNames/corrMetricFileNames if your files use different names.'], ...
           strjoin(missingMetricFiles, '\n  '), nmOutputDir);
end

% Association model settings.
% Column 2 of DG_thetaR/DG_Corr files is used as the response variable.
% Column 3 is percentage error and is not used here because error magnitude
% does not directly indicate whether the achieved behavior is high or low.
associationRidgeLambda = 1e-2;
associationBalanceSamplesAcrossRegimes = true;
associationTopKHeatmap = 20;
associationTopKLabels = 8;

AssocData = build_weight_behavior_association_dataset( ...
    NM, ...
    thetaMetricFiles, ...
    corrMetricFiles, ...
    averagedScales, ...
    conditionLabelsShort, ...
    associationBalanceSamplesAcrossRegimes);

AssocModel = fit_theta_corr_ridge_association( ...
    AssocData.X, ...
    AssocData.thetaRatio, ...
    AssocData.corrValue, ...
    associationRidgeLambda, ...
    nConn);

associationImportance = hypot(AssocModel.betaTheta, AssocModel.betaCorr);
associationImportance(~isfinite(associationImportance)) = -Inf;
[~, topAssocIdxAll] = sort(associationImportance, 'descend');
topAssocIdxAll = topAssocIdxAll(isfinite(associationImportance(topAssocIdxAll)) & associationImportance(topAssocIdxAll) > -Inf);

topAssocIdxHeatmap = topAssocIdxAll(1:min(associationTopKHeatmap, numel(topAssocIdxAll)));
topAssocIdxLabels  = topAssocIdxAll(1:min(associationTopKLabels,  numel(topAssocIdxAll)));

fig3 = figure(3);
set(fig3, 'Name', 'Figure 3: connection association with achieved theta/correlation', ...
    'Position', [130 90 1450 680], 'Color', 'w');

plot_connection_behavior_association( ...
    AssocModel.betaTheta, ...
    AssocModel.betaCorr, ...
    DGConnectionNames, ...
    eiTags, ...
    isExcSource, ...
    topAssocIdxLabels, ...
    topAssocIdxHeatmap, ...
    associationRidgeLambda);

fprintf('\n===== Connection association summary =====\n');
fprintf('Figure 3 uses logged NM weight states and metric values, but does not plot iteration trajectories.\n');
fprintf('Feature: log2(w / mean_4(w^n)) across 67 DG connections.\n');
fprintf('Response 1: achieved theta ratio from DG_thetaR_and_Error column 2.\n');
fprintf('Response 2: achieved DG correlation metric from DG_Corr_and_Error column 2.\n');
fprintf('Samples used after balancing: %d total; %d per regime.\n', ...
    size(AssocData.X, 1), AssocData.nUsePerRegime);
fprintf('Ridge lambda: %.4g. Coefficients are standardized association coefficients.\n', ...
    associationRidgeLambda);
fprintf('Top connection associations by sqrt(beta_theta^2 + beta_corr^2):\n');
for ii = 1:numel(topAssocIdxHeatmap)
    idx = topAssocIdxHeatmap(ii);
    fprintf('%2d. %-20s  beta_theta = %+8.4f  beta_corr = %+8.4f  importance = %.4f\n', ...
        ii, DGConnectionNames{idx}, AssocModel.betaTheta(idx), AssocModel.betaCorr(idx), associationImportance(idx));
end
fprintf('==========================================\n');

%% ==================== FIGURE 5D: PCA trajectory ====================
fig5 = figure(5);
set(fig5, 'Name', 'PCA trajectory of log2(w^n/mean_4(w^n))', ...
    'Position', [260 200 900 720], 'Color', 'w');

plot_pca_trajectories( ...
    NM.allScales, ...
    NM.allIterations, ...
    NM.allLosses, ...
    conditionLabels, ...
    finalRowMode);

title('PCA trajectory of network-level scaling factors', ...
    'FontWeight', 'bold', 'Interpreter', 'none');

%% ==================== FIGURE 6: PCA relative to mean final w^n ====================
fig6 = figure(6);
set(fig6, 'Name', 'Figure 6: PCA of log2(w^n / mean_4(w^n))', ...
    'Position', [320 220 900 720], 'Color', 'w');

plot_pca_relative_to_mean_wn( ...
    NM.allScales, ...
    NM.allIterations, ...
    NM.allLosses, ...
    averagedScales, ...
    conditionLabels, ...
    finalRowMode);

title('PCA of network-level weight deviations from mean optimized solution', ...
    'FontWeight', 'bold', 'Interpreter', 'none');

%% ==================== FIGURE 7: Parallel coordinates, all 67 connections ====================
% Each row = one optimized regime.
% Each column = one connection.
% Value = log2(w^n / mean_4(w^n)).
D_final = DeltaFinal.';   % nCond x 67

fig7 = figure(7);
set(fig7, 'Name', 'Figure 7: Parallel coordinates of all 67 average-normalized weights', ...
    'Position', [120 80 1500 620], 'Color', 'w');

regimeGroup = categorical(conditionLabelsShort(:), conditionLabelsShort, conditionLabelsShort);

parallelcoords(D_final, ...
    'Group', regimeGroup, ...
    'Labels', DGConnectionNames, ...
    'LineWidth', 1.8);

title('Parallel coordinates of all 67 connections', ...
    'FontWeight', 'bold', ...
    'Interpreter', 'none');

ylabel('log2(w^n / mean_4(w^n))');
grid on;
box on;

ax = gca;
ax.FontSize = 7;
ax.XTickLabelRotation = 70;

legend('Location', 'bestoutside', 'Interpreter', 'none');


%% ==================== FIGURE 8: Parallel coordinates, top 10 varying connections ====================
% Select connections with the largest variance across the four final regimes.
topK_parallel = 10;

connVar = var(D_final, 0, 1, 'omitnan');
[~, topParallelIdx] = maxk(connVar, min(topK_parallel, nConn));

D_top = D_final(:, topParallelIdx);
topLabels = DGConnectionNames(topParallelIdx);

fig8 = figure(8);
set(fig8, 'Name', 'Figure 8: Parallel coordinates of top varying average-normalized weights', ...
    'Position', [160 120 1100 620], 'Color', 'w');

parallelcoords(D_top, ...
    'Group', regimeGroup, ...
    'Labels', topLabels, ...
    'LineWidth', 2.4);

title(sprintf('Parallel coordinates of top %d regime-varying connections', numel(topParallelIdx)), ...
    'FontWeight', 'bold', ...
    'Interpreter', 'none');

ylabel('log2(w^n / mean_4(w^n))');
grid on;
box on;

ax = gca;
ax.FontSize = 10;
ax.XTickLabelRotation = 40;

legend('Location', 'bestoutside', 'Interpreter', 'none');


%% ==================== FIGURE 9: Multinomial-style logistic regression visualization ====================
% Goal:
%   Classify optimized regime from the 67 connection-scaling features.
%
% Important:
%   This is exploratory/descriptive because trajectory points from the same
%   optimization are correlated. Interpret coefficients as regime-discriminating
%   features, not as causal mechanisms.

Xcell = cell(nCond, 1);
Ycell = cell(nCond, 1);

for k = 1:nCond
    % Normalize every trajectory point by the average final optimized weight.
    % Xk value = log2(w / mean_4(w^n)).
    Xk = safe_log2(NM.allScales{k} ./ averagedScales);

    validRows = all(isfinite(Xk), 2);
    Xk = Xk(validRows, :);

    Xcell{k} = Xk;
    Ycell{k} = k * ones(size(Xk, 1), 1);
end

% Balance the number of trajectory samples across regimes.
% This avoids a longer optimization trajectory dominating the classifier.
nRowsEach = cellfun(@(x) size(x, 1), Xcell);
nUse = min(nRowsEach);

Xlog = [];
Ylog = [];

for k = 1:nCond
    idxUse = round(linspace(1, size(Xcell{k}, 1), nUse));
    Xlog = [Xlog; Xcell{k}(idxUse, :)]; %#ok<AGROW>
    Ylog = [Ylog; Ycell{k}(idxUse)]; %#ok<AGROW>
end

% Remove constant or invalid features.
featStd = std(Xlog, 0, 1, 'omitnan');
validFeat = isfinite(featStd) & (featStd > 0);

if nnz(validFeat) < 2
    error('Logistic regression requires at least two non-constant weight features.');
end

Xfeat = Xlog(:, validFeat);

% Z-score features so logistic coefficients are comparable across connections.
[Xz, muLog, sigmaLog] = zscore(Xfeat);
sigmaLog(sigmaLog == 0 | ~isfinite(sigmaLog)) = 1; %#ok<NASGU>
muLog(~isfinite(muLog)) = 0; %#ok<NASGU>

% One-vs-rest logistic regression.
% This is a practical multinomial-style representation:
% one classifier separates each regime from the other three regimes.
lambdaLogistic = 1e-2;

coefValid = NaN(nnz(validFeat), nCond);
scoreOVR = NaN(size(Xz, 1), nCond);

for c = 1:nCond
    yBinary = (Ylog == c);

    mdl = fitclinear(Xz, yBinary, ...
        'Learner', 'logistic', ...
        'Regularization', 'ridge', ...
        'Lambda', lambdaLogistic, ...
        'Solver', 'lbfgs', ...
        'ClassNames', [false true]);

    coefValid(:, c) = mdl.Beta;

    [~, scoreTmp] = predict(mdl, Xz);

    % scoreTmp(:,2) corresponds to the positive class: Y == c.
    scoreOVR(:, c) = scoreTmp(:, 2);
end

[~, Yhat] = max(scoreOVR, [], 2);
trainAcc = mean(Yhat == Ylog);

% Put coefficients back into 67-connection space.
coefAll = NaN(nConn, nCond);
coefAll(validFeat, :) = coefValid;

% Feature importance = largest absolute one-vs-rest coefficient across regimes.
logisticImportance = max(abs(coefAll), [], 2, 'omitnan');

topK_logistic = 20;
[~, topLogisticIdx] = maxk(logisticImportance, min(topK_logistic, nConn));

coefTop = coefAll(topLogisticIdx, :);
coefTopLabels = DGConnectionNames(topLogisticIdx);

% Confusion matrix.
C = confusionmat(Ylog, Yhat, 'Order', 1:nCond);
Cnorm = C ./ max(sum(C, 2), 1);

fig9 = figure(9);
set(fig9, 'Name', 'Figure 9: Logistic regression regime-classification visualization', ...
    'Position', [180 80 1350 620], 'Color', 'w');

tiledlayout(1, 2, 'TileSpacing', 'compact', 'Padding', 'compact');

% -------- Panel A: confusion matrix --------
nexttile;
imagesc(Cnorm);
axis square;
colormap(gca, parula);
colorbar;

set(gca, ...
    'XTick', 1:nCond, ...
    'XTickLabel', conditionLabelsShort, ...
    'YTick', 1:nCond, ...
    'YTickLabel', conditionLabelsShort, ...
    'TickLabelInterpreter', 'none', ...
    'FontSize', 10);

xlabel('Predicted regime');
ylabel('True regime');
title(sprintf('One-vs-rest logistic classification\ntraining accuracy = %.1f%%', 100 * trainAcc), ...
    'FontWeight', 'bold', ...
    'Interpreter', 'none');

for i = 1:nCond
    for j = 1:nCond
        text(j, i, sprintf('%.2f', Cnorm(i, j)), ...
            'HorizontalAlignment', 'center', ...
            'VerticalAlignment', 'middle', ...
            'FontWeight', 'bold', ...
            'Color', 'w');
    end
end

% -------- Panel B: coefficient heatmap --------
nexttile;
imagesc(coefTop);
box on;

maxCoef = max(abs(coefTop(:)), [], 'omitnan');
if isempty(maxCoef) || ~isfinite(maxCoef) || maxCoef == 0
    maxCoef = 1;
end
caxis([-maxCoef maxCoef]);
colormap(gca, blue_white_red(256));
cb = colorbar;
cb.Label.String = 'Logistic coefficient';
cb.Label.FontWeight = 'bold';

set(gca, ...
    'XTick', 1:nCond, ...
    'XTickLabel', conditionLabelsShort, ...
    'YTick', 1:numel(coefTopLabels), ...
    'YTickLabel', coefTopLabels, ...
    'TickLabelInterpreter', 'none', ...
    'FontSize', 9);

xlabel('One-vs-rest regime classifier');
ylabel('Connection');
title(sprintf('Top %d regime-discriminating connections', numel(topLogisticIdx)), ...
    'FontWeight', 'bold', ...
    'Interpreter', 'none');

fprintf('\n===== Logistic regression summary =====\n');
fprintf('Input feature: log2(w / mean_4(w^n)) across 67 connections.\n');
fprintf('Balanced samples per regime: %d trajectory points.\n', nUse);
fprintf('Training accuracy: %.2f%%\n', 100 * trainAcc);
fprintf('Top regime-discriminating connections by max |logistic coefficient|:\n');

for ii = 1:numel(topLogisticIdx)
    idx = topLogisticIdx(ii);
    fprintf('%2d. %-20s  importance = %.4f\n', ...
        ii, DGConnectionNames{idx}, logisticImportance(idx));
end
fprintf('======================================\n');

%% ==================== Helper functions ==================================

function AssocData = build_weight_behavior_association_dataset(NM, thetaFiles, corrFiles, averagedScales, conditionLabelsShort, balanceSamples)
    nCondLocal = numel(thetaFiles);

    Xcell = cell(nCondLocal, 1);
    thetaCell = cell(nCondLocal, 1);
    corrCell = cell(nCondLocal, 1);
    groupCell = cell(nCondLocal, 1);
    iterCell = cell(nCondLocal, 1);
    alignModes = cell(nCondLocal, 1);

    for kk = 1:nCondLocal
        thetaLog = read_metric_error_file(thetaFiles{kk});
        corrLog  = read_metric_error_file(corrFiles{kk});

        [Xk, thetaValue, corrValue, iterK, alignMode] = align_nm_weights_with_behavior_logs( ...
            NM.allScales{kk}, ...
            NM.allIterations{kk}, ...
            thetaLog, ...
            corrLog, ...
            averagedScales);

        validRows = all(isfinite(Xk), 2) & isfinite(thetaValue(:)) & isfinite(corrValue(:));
        Xk = Xk(validRows, :);
        thetaValue = thetaValue(validRows);
        corrValue = corrValue(validRows);
        iterK = iterK(validRows);

        if isempty(Xk)
            error('No valid aligned weight/metric rows for %s.', conditionLabelsShort{kk});
        end

        Xcell{kk} = Xk;
        thetaCell{kk} = thetaValue(:);
        corrCell{kk} = corrValue(:);
        groupCell{kk} = kk * ones(size(Xk, 1), 1);
        iterCell{kk} = iterK(:);
        alignModes{kk} = alignMode;
    end

    nRowsEach = cellfun(@(x) size(x, 1), Xcell);
    nUse = min(nRowsEach);

    if nUse < 3
        error('Need at least 3 aligned samples per regime for the association model. Current minimum = %d.', nUse);
    end

    X = [];
    thetaRatio = [];
    corrValue = [];
    groupId = [];
    iteration = [];

    for kk = 1:nCondLocal
        if balanceSamples
            idxUse = unique(round(linspace(1, size(Xcell{kk}, 1), nUse)), 'stable');
        else
            idxUse = 1:size(Xcell{kk}, 1);
        end

        X = [X; Xcell{kk}(idxUse, :)]; %#ok<AGROW>
        thetaRatio = [thetaRatio; thetaCell{kk}(idxUse)]; %#ok<AGROW>
        corrValue = [corrValue; corrCell{kk}(idxUse)]; %#ok<AGROW>
        groupId = [groupId; groupCell{kk}(idxUse)]; %#ok<AGROW>
        iteration = [iteration; iterCell{kk}(idxUse)]; %#ok<AGROW>
    end

    AssocData.X = X;
    AssocData.thetaRatio = thetaRatio(:);
    AssocData.corrValue = corrValue(:);
    AssocData.groupId = groupId(:);
    AssocData.iteration = iteration(:);
    AssocData.nRowsEachBeforeBalance = nRowsEach;
    AssocData.nUsePerRegime = nUse;
    AssocData.balanceSamplesAcrossRegimes = balanceSamples;
    AssocData.alignmentModes = alignModes;
end

function [X, thetaValue, corrValue, iterOut, alignMode] = align_nm_weights_with_behavior_logs(nmScales, nmIterations, thetaLog, corrLog, averagedScales)
    nmIterations = nmIterations(:);
    Xall = safe_log2(nmScales ./ averagedScales);

    sameLength = numel(nmIterations) == numel(thetaLog.iteration) && ...
                 numel(nmIterations) == numel(corrLog.iteration);

    if sameLength && all(nmIterations == thetaLog.iteration(:)) && all(nmIterations == corrLog.iteration(:))
        X = Xall;
        thetaValue = thetaLog.value(:);
        corrValue = corrLog.value(:);
        iterOut = nmIterations;
        alignMode = 'row-wise-with-duplicate-iterations-preserved';
        return;
    end

    % Fallback: collapse repeated entries to the last row per iteration,
    % then align weights/theta/correlation by common iteration index.
    nmCollapsed = keep_last_weight_row_per_iteration(nmIterations, Xall);
    thetaCollapsed = keep_last_metric_row_per_iteration(thetaLog);
    corrCollapsed  = keep_last_metric_row_per_iteration(corrLog);

    [iterTheta, idxNM1, idxTheta] = intersect(nmCollapsed.iteration, thetaCollapsed.iteration, 'stable');
    [iterOut, idxTmp, idxCorr] = intersect(iterTheta, corrCollapsed.iteration, 'stable');

    if isempty(iterOut)
        error('NM, theta, and correlation logs do not share any common iteration indices.');
    end

    idxNM = idxNM1(idxTmp);
    idxTheta = idxTheta(idxTmp);

    X = nmCollapsed.X(idxNM, :);
    thetaValue = thetaCollapsed.value(idxTheta);
    corrValue = corrCollapsed.value(idxCorr);
    alignMode = 'last-row-per-iteration';
end

function weightLogCollapsed = keep_last_weight_row_per_iteration(iter, X)
    iter = iter(:);

    [~, idxFromReversed] = unique(flipud(iter), 'stable');
    lastIdx = sort(numel(iter) - idxFromReversed + 1);

    weightLogCollapsed.iteration = iter(lastIdx);
    weightLogCollapsed.X = X(lastIdx, :);
end

function AssocModel = fit_theta_corr_ridge_association(X, thetaRatio, corrValue, lambda, nConn)
    if nargin < 5
        nConn = size(X, 2);
    end

    featureStd = std(X, 0, 1, 'omitnan');
    validFeat = isfinite(featureStd) & (featureStd > 0);

    if nnz(validFeat) < 2
        error('Association model requires at least two non-constant connection features.');
    end

    Xvalid = X(:, validFeat);
    [Xz, ~, sigmaX] = zscore(Xvalid);
    sigmaX(sigmaX == 0 | ~isfinite(sigmaX)) = 1; %#ok<NASGU>

    thetaZ = zscore_response(thetaRatio, 'theta ratio');
    corrZ = zscore_response(corrValue, 'correlation metric');

    betaThetaValid = ridge_beta_closed_form(Xz, thetaZ, lambda);
    betaCorrValid = ridge_beta_closed_form(Xz, corrZ, lambda);

    betaTheta = NaN(nConn, 1);
    betaCorr = NaN(nConn, 1);
    betaTheta(validFeat) = betaThetaValid;
    betaCorr(validFeat) = betaCorrValid;

    yThetaHat = Xz * betaThetaValid;
    yCorrHat = Xz * betaCorrValid;

    AssocModel.betaTheta = betaTheta;
    AssocModel.betaCorr = betaCorr;
    AssocModel.validFeat = validFeat(:);
    AssocModel.lambda = lambda;
    AssocModel.thetaR2 = compute_r2(thetaZ, yThetaHat);
    AssocModel.corrR2 = compute_r2(corrZ, yCorrHat);
end

function yZ = zscore_response(y, responseName)
    y = y(:);
    yMean = mean(y, 'omitnan');
    yStd = std(y, 0, 'omitnan');

    if ~isfinite(yStd) || yStd <= 0
        error('Response variable %s has zero or invalid variance.', responseName);
    end

    yZ = (y - yMean) / yStd;
end

function beta = ridge_beta_closed_form(Xz, yZ, lambda)
    if nargin < 3 || isempty(lambda)
        lambda = 1e-2;
    end

    p = size(Xz, 2);
    beta = (Xz' * Xz + lambda * eye(p)) \ (Xz' * yZ);
end

function r2 = compute_r2(y, yhat)
    y = y(:);
    yhat = yhat(:);

    ssRes = sum((y - yhat).^2, 'omitnan');
    ssTot = sum((y - mean(y, 'omitnan')).^2, 'omitnan');

    if isfinite(ssTot) && ssTot > 0
        r2 = 1 - ssRes / ssTot;
    else
        r2 = NaN;
    end
end

function plot_connection_behavior_association(betaTheta, betaCorr, connNames, eiTags, isExcSource, labelIdx, heatmapIdx, lambda)
    betaTheta = betaTheta(:);
    betaCorr = betaCorr(:);
    isExcSource = isExcSource(:);

    valid = isfinite(betaTheta) & isfinite(betaCorr);
    if nnz(valid) == 0
        error('No finite theta/correlation association coefficients to plot.');
    end

    tiledlayout(1, 2, 'TileSpacing', 'compact', 'Padding', 'compact');

    % ---------------- Panel A: 2D coefficient map ----------------
    nexttile;
    hold on;

    idxExc = valid & isExcSource;
    idxInh = valid & ~isExcSource;

    scatter(betaTheta(idxExc), betaCorr(idxExc), 70, ...
        'o', ...
        'filled', ...
        'MarkerFaceColor', [0.75 0.25 0.20], ...
        'MarkerEdgeColor', 'k', ...
        'LineWidth', 0.7, ...
        'DisplayName', 'Excitatory-source');

    scatter(betaTheta(idxInh), betaCorr(idxInh), 78, ...
        '^', ...
        'filled', ...
        'MarkerFaceColor', [0.20 0.35 0.75], ...
        'MarkerEdgeColor', 'k', ...
        'LineWidth', 0.7, ...
        'DisplayName', 'Inhibitory-source');

    xline(0, 'k-', 'LineWidth', 0.9, 'HandleVisibility', 'off');
    yline(0, 'k-', 'LineWidth', 0.9, 'HandleVisibility', 'off');

    maxAbs = max(abs([betaTheta(valid); betaCorr(valid)]), [], 'omitnan');
    if isempty(maxAbs) || ~isfinite(maxAbs) || maxAbs <= 0
        maxAbs = 1;
    end
    axisLimit = 1.15 * maxAbs;
    xlim([-axisLimit, axisLimit]);
    ylim([-axisLimit, axisLimit]);
    axis square;

    add_nonoverlap_labels(betaTheta, betaCorr, connNames, eiTags, labelIdx, axisLimit);

    xlabel('Association with achieved theta ratio, standardized ridge \beta', ...
        'FontSize', 12, 'FontWeight', 'bold');
    ylabel('Association with achieved DG correlation, standardized ridge \beta', ...
        'FontSize', 12, 'FontWeight', 'bold');
    title('Connection-wise association map', ...
        'FontWeight', 'bold', 'Interpreter', 'none');
    legend('Location', 'bestoutside', 'Interpreter', 'none');
    grid on;
    box on;

    % ---------------- Panel B: top association coefficient heatmap ----------------
    nexttile;

    coefTop = [betaTheta(heatmapIdx), betaCorr(heatmapIdx)];
    rowLabels = connNames(heatmapIdx);

    imagesc(coefTop);
    box on;

    maxCoef = max(abs(coefTop(:)), [], 'omitnan');
    if isempty(maxCoef) || ~isfinite(maxCoef) || maxCoef == 0
        maxCoef = 1;
    end
    caxis([-maxCoef maxCoef]);
    colormap(gca, blue_white_red(256));

    cb = colorbar;
    cb.Label.String = 'Standardized ridge coefficient';
    cb.Label.FontWeight = 'bold';

    set(gca, ...
        'XTick', 1:2, ...
        'XTickLabel', {'Theta ratio', 'DG correlation'}, ...
        'YTick', 1:numel(rowLabels), ...
        'YTickLabel', rowLabels, ...
        'TickLabelInterpreter', 'none', ...
        'FontSize', 9);

    xtickangle(20);
    ylabel('Connection');
    title(sprintf('Top %d connection associations, ridge \lambda = %.3g', numel(heatmapIdx), lambda), ...
        'FontWeight', 'bold', 'Interpreter', 'none');
end


function BehaviorMetrics = read_theta_corr_metric_logs(thetaFiles, corrFiles, selectedFinalIter, conditionLabels, conditionLabelsShort)
    nCondLocal = numel(thetaFiles);
    BehaviorMetrics = struct([]);

    for kk = 1:nCondLocal
        thetaLog = read_metric_error_file(thetaFiles{kk});
        corrLog  = read_metric_error_file(corrFiles{kk});

        [iter, thetaValue, thetaErrPct, corrValue, corrErrPct, alignMode] = ...
            align_theta_corr_logs(thetaLog, corrLog);

        selectedIdx = select_behavior_metric_index(iter, selectedFinalIter(kk));

        BehaviorMetrics(kk).conditionLabel = conditionLabels{kk};
        BehaviorMetrics(kk).conditionLabelShort = conditionLabelsShort{kk};
        BehaviorMetrics(kk).iteration = iter(:);
        BehaviorMetrics(kk).thetaRatio = thetaValue(:);
        BehaviorMetrics(kk).thetaErrorPct = thetaErrPct(:);
        BehaviorMetrics(kk).corrValue = corrValue(:);
        BehaviorMetrics(kk).corrErrorPct = corrErrPct(:);
        BehaviorMetrics(kk).selectedIndex = selectedIdx;
        BehaviorMetrics(kk).alignmentMode = alignMode;
    end
end

function metricLog = read_metric_error_file(filename)
    if ~isfile(filename)
        error('Metric/error log file not found: %s', filename);
    end

    rawText = fileread(filename);
    rawText = strrep(rawText, ';', newline);
    lines = regexp(rawText, '\r\n|\n|\r', 'split');

    rows = cell(0, 1);
    expectedCols = 3;

    for ii = 1:numel(lines)
        line = strtrim(lines{ii});
        if isempty(line)
            continue;
        end

        tokens = regexp(line, '[-+]?\d*\.?\d+(?:[eE][-+]?\d+)?', 'match');
        if isempty(tokens)
            continue;
        end

        values = str2double(tokens);
        values = values(isfinite(values));

        if numel(values) < expectedCols
            warning('Skipping row %d in %s: expected at least %d numeric columns, found %d.', ...
                ii, filename, expectedCols, numel(values));
            continue;
        end

        rows{end+1, 1} = values(1:expectedCols); %#ok<AGROW>
    end

    if isempty(rows)
        error('No valid metric/error rows found in %s. Expected rows: iteration, metric value, percentage error.', filename);
    end

    M = vertcat(rows{:});
    metricLog.iteration = M(:, 1);
    metricLog.value = M(:, 2);
    metricLog.errorPct = M(:, 3);
end

function [iter, thetaValue, thetaErrPct, corrValue, corrErrPct, alignMode] = align_theta_corr_logs(thetaLog, corrLog)
    sameLength = numel(thetaLog.iteration) == numel(corrLog.iteration);

    if sameLength && all(thetaLog.iteration(:) == corrLog.iteration(:))
        iter = thetaLog.iteration(:);
        thetaValue = thetaLog.value(:);
        thetaErrPct = thetaLog.errorPct(:);
        corrValue = corrLog.value(:);
        corrErrPct = corrLog.errorPct(:);
        alignMode = 'row-wise';
        return;
    end

    % Fallback: if the two logs are not row-aligned, keep the last recorded
    % value for each iteration and align by common iteration index.
    thetaCollapsed = keep_last_metric_row_per_iteration(thetaLog);
    corrCollapsed  = keep_last_metric_row_per_iteration(corrLog);

    [commonIter, idxTheta, idxCorr] = intersect(thetaCollapsed.iteration, corrCollapsed.iteration, 'stable');

    if isempty(commonIter)
        error('Theta and correlation metric logs do not share any common iteration indices.');
    end

    iter = commonIter(:);
    thetaValue = thetaCollapsed.value(idxTheta);
    thetaErrPct = thetaCollapsed.errorPct(idxTheta);
    corrValue = corrCollapsed.value(idxCorr);
    corrErrPct = corrCollapsed.errorPct(idxCorr);
    alignMode = 'last-row-per-iteration';
end

function metricLogCollapsed = keep_last_metric_row_per_iteration(metricLog)
    iter = metricLog.iteration(:);

    [~, idxFromReversed] = unique(flipud(iter), 'stable');
    lastIdx = sort(numel(iter) - idxFromReversed + 1);

    metricLogCollapsed.iteration = metricLog.iteration(lastIdx);
    metricLogCollapsed.value = metricLog.value(lastIdx);
    metricLogCollapsed.errorPct = metricLog.errorPct(lastIdx);
end

function selectedIdx = select_behavior_metric_index(iter, selectedFinalIter)
    if isfinite(selectedFinalIter)
        selectedIdx = find(iter == selectedFinalIter, 1, 'last');
        if ~isempty(selectedIdx)
            return;
        end
    end

    selectedIdx = numel(iter);
end

function plot_theta_corr_behavior_trajectories(BehaviorMetrics, conditionLabelsShort, targetBand, refBand, thetaBoundary, corrBoundary, finalRowMode)
    nCondLocal = numel(BehaviorMetrics);
    colors = lines(nCondLocal);

    allTheta = [];
    allCorr = [];
    allThetaErr = [];
    allCorrErr = [];

    tiledlayout(1, 2, 'TileSpacing', 'compact', 'Padding', 'compact');

    % ---------------- Panel A: achieved behavior/output space ----------------
    nexttile;
    hold on;

    for kk = 1:nCondLocal
        theta = BehaviorMetrics(kk).thetaRatio(:);
        corrVal = BehaviorMetrics(kk).corrValue(:);
        iter = BehaviorMetrics(kk).iteration(:);
        finalIdx = BehaviorMetrics(kk).selectedIndex;

        valid = isfinite(theta) & isfinite(corrVal);
        theta = theta(valid);
        corrVal = corrVal(valid);
        iter = iter(valid);

        if isempty(theta)
            warning('No valid theta/correlation metric rows for %s.', conditionLabelsShort{kk});
            continue;
        end

        finalIdxValid = find(iter == BehaviorMetrics(kk).iteration(finalIdx), 1, 'last');
        if isempty(finalIdxValid)
            finalIdxValid = numel(theta);
        end

        plot(theta, corrVal, '-o', ...
            'Color', colors(kk, :), ...
            'LineWidth', 1.2, ...
            'MarkerSize', 3.0, ...
            'DisplayName', conditionLabelsShort{kk});

        plot(theta(1), corrVal(1), 'o', ...
            'Color', colors(kk, :), ...
            'MarkerFaceColor', 'w', ...
            'MarkerSize', 7.0, ...
            'LineWidth', 1.2, ...
            'HandleVisibility', 'off');

        plot(theta(finalIdxValid), corrVal(finalIdxValid), 's', ...
            'Color', colors(kk, :), ...
            'MarkerFaceColor', colors(kk, :), ...
            'MarkerSize', 8.5, ...
            'LineWidth', 1.4, ...
            'HandleVisibility', 'off');

        text(theta(finalIdxValid), corrVal(finalIdxValid), ...
            sprintf('  %s', conditionLabelsShort{kk}), ...
            'Color', colors(kk, :), ...
            'FontSize', 9, ...
            'FontWeight', 'bold', ...
            'Interpreter', 'none');

        allTheta = [allTheta; theta(:)]; %#ok<AGROW>
        allCorr = [allCorr; corrVal(:)]; %#ok<AGROW>
    end

    if ~isempty(thetaBoundary) && isfinite(thetaBoundary)
        xline(thetaBoundary, 'k--', 'LineWidth', 1.0, 'HandleVisibility', 'off');
    end
    if ~isempty(corrBoundary) && isfinite(corrBoundary)
        yline(corrBoundary, 'k--', 'LineWidth', 1.0, 'HandleVisibility', 'off');
    end

    xlabel(sprintf('Theta ratio: PSD area %.3g-%.3g Hz / %.3g-%.3g Hz', ...
        targetBand(1), targetBand(2), refBand(1), refBand(2)));
    ylabel('DG correlation metric');
    title('Achieved theta-correlation behavior space', ...
        'FontWeight', 'bold', 'Interpreter', 'none');
    legend('Location', 'best', 'Interpreter', 'none');
    grid on;
    box on;
    pad_axis_limits(allTheta, allCorr);

    % ---------------- Panel B: objective-error space ----------------
    nexttile;
    hold on;

    for kk = 1:nCondLocal
        thetaErr = BehaviorMetrics(kk).thetaErrorPct(:);
        corrErr = BehaviorMetrics(kk).corrErrorPct(:);
        iter = BehaviorMetrics(kk).iteration(:);
        finalIdx = BehaviorMetrics(kk).selectedIndex;

        valid = isfinite(thetaErr) & isfinite(corrErr);
        thetaErr = thetaErr(valid);
        corrErr = corrErr(valid);
        iter = iter(valid);

        if isempty(thetaErr)
            continue;
        end

        finalIdxValid = find(iter == BehaviorMetrics(kk).iteration(finalIdx), 1, 'last');
        if isempty(finalIdxValid)
            finalIdxValid = numel(thetaErr);
        end

        plot(thetaErr, corrErr, '-o', ...
            'Color', colors(kk, :), ...
            'LineWidth', 1.2, ...
            'MarkerSize', 3.0, ...
            'DisplayName', conditionLabelsShort{kk});

        plot(thetaErr(finalIdxValid), corrErr(finalIdxValid), 's', ...
            'Color', colors(kk, :), ...
            'MarkerFaceColor', colors(kk, :), ...
            'MarkerSize', 8.5, ...
            'LineWidth', 1.4, ...
            'HandleVisibility', 'off');

        allThetaErr = [allThetaErr; thetaErr(:)]; %#ok<AGROW>
        allCorrErr = [allCorrErr; corrErr(:)]; %#ok<AGROW>
    end

    xlabel('Theta percentage error (%)');
    ylabel('Correlation percentage error (%)');
    title(sprintf('Objective-error space, selected final point = %s', finalRowMode), ...
        'FontWeight', 'bold', 'Interpreter', 'none');
    legend('Location', 'best', 'Interpreter', 'none');
    grid on;
    box on;
    pad_axis_limits(allThetaErr, allCorrErr);
end

function pad_axis_limits(xVals, yVals)
    xVals = xVals(isfinite(xVals));
    yVals = yVals(isfinite(yVals));

    if isempty(xVals) || isempty(yVals)
        return;
    end

    xMin = min(xVals);
    xMax = max(xVals);
    yMin = min(yVals);
    yMax = max(yVals);

    if xMin == xMax
        xPad = max(abs(xMin) * 0.05, 1e-3);
    else
        xPad = 0.06 * (xMax - xMin);
    end

    if yMin == yMax
        yPad = max(abs(yMin) * 0.05, 1e-3);
    else
        yPad = 0.06 * (yMax - yMin);
    end

    xlim([xMin - xPad, xMax + xPad]);
    ylim([yMin - yPad, yMax + yPad]);
end

function [t2, y2, id2] = restrict_window(t, y, id, low, up)
    m  = (t >= low) & (t <= up);
    t2 = t(m);
    y2 = y(m);
    id2 = id(m);
end

function [f, Pxx] = compute_psd_consistent(x, fs, doNormalize)
    if nargin < 3
        doNormalize = true;
    end

    if isempty(x) || numel(x) < 8
        f = [];
        Pxx = [];
        return;
    end

    x = double(x(:));
    x = x - mean(x);

    nperseg  = min(256, numel(x));
    noverlap = floor(nperseg / 2);
    nfft     = 1024;

    [Pxx, f] = pwelch(x, hann(nperseg), noverlap, nfft, fs);

    if doNormalize
        Pxx = normalize_psd_area(f, Pxx);
    end
end

function Pxx = normalize_psd_area(f, Pxx)
    area_val = trapz(f, Pxx);

    if isfinite(area_val) && area_val > 0
        Pxx = Pxx / area_val;
    else
        Pxx(:) = NaN;
    end
end

function ratio = bandpower_ratio(f, Pxx, targetBand, refBand)
    if isempty(f) || isempty(Pxx)
        ratio = NaN;
        return;
    end

    f = f(:);
    Pxx = Pxx(:);

    targetMask = (f >= targetBand(1)) & (f <= targetBand(2));
    refMask    = (f >= refBand(1))    & (f <= refBand(2));

    if nnz(targetMask) < 2 || nnz(refMask) < 2
        ratio = NaN;
        return;
    end

    targetPower = trapz(f(targetMask), Pxx(targetMask));
    refPower    = trapz(f(refMask),    Pxx(refMask));

    if isfinite(refPower) && refPower > 0
        ratio = targetPower / refPower;
    else
        ratio = NaN;
    end
end

function NM = read_nm_output_files(nmFiles, nParams, rowMode)
    nFiles = numel(nmFiles);
    NM = struct();
    NM.finalScales = NaN(nFiles, nParams);
    NM.finalLoss = NaN(nFiles, 1);
    NM.finalIter = NaN(nFiles, 1);
    NM.finalRowIndex = NaN(nFiles, 1);
    NM.allScales = cell(nFiles, 1);
    NM.allIterations = cell(nFiles, 1);
    NM.allLosses = cell(nFiles, 1);

    for k = 1:nFiles
        M = read_nm_output_file(nmFiles{k}, nParams);
        [rowIdx, selectedRow] = select_nm_row(M, rowMode);

        NM.finalIter(k) = selectedRow(1);
        NM.finalLoss(k) = selectedRow(2);
        NM.finalScales(k, :) = selectedRow(3:(2+nParams));
        NM.finalRowIndex(k) = rowIdx;

        NM.allIterations{k} = M(:, 1);
        NM.allLosses{k} = M(:, 2);
        NM.allScales{k} = M(:, 3:(2+nParams));
    end
end

function M = read_nm_output_file(filename, nParams)
    if ~isfile(filename)
        error('NM output file not found: %s', filename);
    end

    rawText = fileread(filename);
    rawText = strrep(rawText, ';', newline);
    lines = regexp(rawText, '\r\n|\n|\r', 'split');

    expectedCols = 2 + nParams;
    rows = cell(0, 1);

    for i = 1:numel(lines)
        line = strtrim(lines{i});
        if isempty(line)
            continue;
        end

        tokens = regexp(line, '[-+]?\d*\.?\d+(?:[eE][-+]?\d+)?', 'match');
        if isempty(tokens)
            continue;
        end

        values = str2double(tokens);
        values = values(isfinite(values));

        if numel(values) < expectedCols
            warning('Skipping row %d in %s: expected at least %d numeric columns, found %d.', ...
                i, filename, expectedCols, numel(values));
            continue;
        end

        rows{end+1, 1} = values(1:expectedCols); %#ok<AGROW>
    end

    if isempty(rows)
        error('No valid NM rows found in %s. Expected rows with iteration, loss, and %d scaling factors.', ...
            filename, nParams);
    end

    M = vertcat(rows{:});
end

function [rowIdx, selectedRow] = select_nm_row(M, rowMode)
    switch lower(strtrim(rowMode))
        case 'last'
            rowIdx = size(M, 1);
        case 'min_loss'
            [~, rowIdx] = min(M(:, 2));
        otherwise
            error('Unknown rowMode: %s. Use ''last'' or ''min_loss''.', rowMode);
    end
    selectedRow = M(rowIdx, :);
end

function y = safe_log2(x)
    y = NaN(size(x));
    valid = isfinite(x) & (x > 0);
    y(valid) = log2(x(valid));
end

function [sourceNames, targetNames, isExcSource, eiTags] = classify_connections(connNames)
    sourceNames = cell(size(connNames));
    targetNames = cell(size(connNames));
    isExcSource = false(size(connNames));
    eiTags = cell(size(connNames));

    excSources = {'LEC', 'MEC', 'DGGC', 'DGMC'};

    for i = 1:numel(connNames)
        parts = split(string(connNames{i}), '_');
        if numel(parts) ~= 2
            error('Connection name must be source_target format: %s', connNames{i});
        end

        sourceNames{i} = char(parts(1));
        targetNames{i} = char(parts(2));
        isExcSource(i) = ismember(sourceNames{i}, excSources);

        if isExcSource(i)
            eiTags{i} = '[E]';
        else
            eiTags{i} = '[I]';
        end
    end
end

function plot_weight_heatmap(DeltaFinal, connNames, targetNames, isExcSource, plotExc, condLabels, climDelta, titleText, showXAxis)
    if nargin < 9
        showXAxis = true;
    end

    idx = find(isExcSource == plotExc);
    data = DeltaFinal(idx, :);
    labels = connNames(idx);
    targetsSubset = targetNames(idx);

    imagesc(data);
    caxis(climDelta);
    box on;

    ax = gca;
    set(ax, 'YTick', 1:numel(labels), 'YTickLabel', labels, ...
        'TickLabelInterpreter', 'none');

    ax.YAxis.FontSize = 7;

    if showXAxis
        set(ax, 'XTick', 1:numel(condLabels), 'XTickLabel', condLabels);
        ax.XAxis.FontSize = 12;
        xtickangle(25);
        xlabel('Optimized regime', 'FontSize', 13, 'FontWeight', 'bold');
    else
        set(ax, 'XTick', 1:numel(condLabels), 'XTickLabel', []);
        xlabel('');
    end

    title(titleText, 'Interpreter', 'latex', 'FontSize', 12, 'FontWeight', 'bold');
%     ylabel('Connection', 'FontSize', 12, 'FontWeight', 'bold');

%     draw_target_separators(targetsSubset, numel(condLabels));
end

function draw_target_separators(targetsSubset, nColumns)
    if isempty(targetsSubset)
        return;
    end

    for i = 1:(numel(targetsSubset)-1)
        if ~strcmp(targetsSubset{i}, targetsSubset{i+1})
            y = i + 0.5;
            line([0.5, nColumns + 0.5], [y, y], 'Color', [0 0 0], 'LineWidth', 0.8);
        end
    end
end

function topIdx = select_top_contrast_by_quadrant(S_theta, S_corr, nPerQuadrant)
    S_theta = S_theta(:);
    S_corr = S_corr(:);

    valid = isfinite(S_theta) & isfinite(S_corr);
    magnitude = hypot(S_theta, S_corr);

    quadrantMasks = { ...
        valid & (S_theta >= 0) & (S_corr >= 0), ...  % high theta / high corr
        valid & (S_theta <  0) & (S_corr >= 0), ...  % low theta / high corr
        valid & (S_theta <  0) & (S_corr <  0), ...  % low theta / low corr
        valid & (S_theta >= 0) & (S_corr <  0)};     % high theta / low corr

    topIdx = [];
    for q = 1:numel(quadrantMasks)
        idx = find(quadrantMasks{q});
        if isempty(idx)
            continue;
        end

        [~, order] = sort(magnitude(idx), 'descend');
        idx = idx(order(1:min(nPerQuadrant, numel(order))));
        topIdx = [topIdx; idx(:)]; %#ok<AGROW>
    end

    % Keep the final order by descending total contrast magnitude.
    if ~isempty(topIdx)
        [~, order] = sort(magnitude(topIdx), 'descend');
        topIdx = topIdx(order);
    end
end

function plot_contrast_scatter(S_theta, S_corr, connNames, eiTags, isExcSource, labelIdx)
    S_theta = S_theta(:);
    S_corr = S_corr(:);
    isExcSource = isExcSource(:);

    valid = isfinite(S_theta) & isfinite(S_corr);
    if nnz(valid) == 0
        error('No finite theta/correlation contrast scores to plot.');
    end

    labelIdx = labelIdx(:);
    labelIdx = labelIdx(labelIdx >= 1 & labelIdx <= numel(connNames));
    labelIdx = labelIdx(isfinite(S_theta(labelIdx)) & isfinite(S_corr(labelIdx)));

    hold on;

    idxExc = valid & isExcSource;
    idxInh = valid & ~isExcSource;

    scatter(S_theta(idxExc), S_corr(idxExc), 70, ...
        'o', ...
        'filled', ...
        'MarkerFaceColor', [0.75 0.25 0.20], ...
        'MarkerEdgeColor', 'k', ...
        'LineWidth', 0.7, ...
        'DisplayName', 'Excitatory-source');

    scatter(S_theta(idxInh), S_corr(idxInh), 78, ...
        '^', ...
        'filled', ...
        'MarkerFaceColor', [0.20 0.35 0.75], ...
        'MarkerEdgeColor', 'k', ...
        'LineWidth', 0.7, ...
        'DisplayName', 'Inhibitory-source');

    xline(0, 'k-', 'LineWidth', 0.9, 'HandleVisibility', 'off');
    yline(0, 'k-', 'LineWidth', 0.9, 'HandleVisibility', 'off');

    maxAbs = max(abs([S_theta(valid); S_corr(valid)]), [], 'omitnan');
    if isempty(maxAbs) || ~isfinite(maxAbs) || maxAbs <= 0
        maxAbs = 1;
    end
    axisLimit = 1.12 * maxAbs;
    xlim([-axisLimit, axisLimit]);
    ylim([-axisLimit, axisLimit]);
    axis square;

    add_nonoverlap_labels(S_theta, S_corr, connNames, eiTags, labelIdx, axisLimit);

    xlabel('$S_{\theta} = mean(High\ theta) - mean(Low\ theta)$', ...
        'Interpreter', 'latex', ...
        'FontSize', 13, ...
        'FontWeight', 'bold');
    ylabel('$S_{corr} = mean(High\ corr) - mean(Low\ corr)$', ...
        'Interpreter', 'latex', ...
        'FontSize', 13, ...
        'FontWeight', 'bold');

    legend('Location', 'bestoutside', 'Interpreter', 'none');
    grid on;
    box on;
end

function add_nonoverlap_labels(S_theta, S_corr, connNames, eiTags, labelIdx, axisLimit)
    if isempty(labelIdx)
        return;
    end

    xRange = 2 * axisLimit;
    yRange = 2 * axisLimit;
    dx = 0.025 * xRange;
    dy = 0.012 * yRange;
    minSep = 0.060 * yRange;

    xText = S_theta(labelIdx);
    yText = S_corr(labelIdx);

    % Place labels outward from the origin.
    for i = 1:numel(labelIdx)
        if xText(i) >= 0
            xText(i) = xText(i) + dx;
        else
            xText(i) = xText(i) - dx;
        end

        if yText(i) >= 0
            yText(i) = yText(i) + dy;
        else
            yText(i) = yText(i) - dy;
        end
    end

    % Reduce vertical overlap separately on the left and right sides.
    sideGroups = {find(S_theta(labelIdx) >= 0), find(S_theta(labelIdx) < 0)};
    for g = 1:numel(sideGroups)
        local = sideGroups{g};
        if numel(local) <= 1
            continue;
        end

        [~, order] = sort(yText(local), 'ascend');
        local = local(order);

        for j = 2:numel(local)
            prev = local(j-1);
            curr = local(j);
            if yText(curr) - yText(prev) < minSep
                yText(curr) = yText(prev) + minSep;
            end
        end

        overflow = yText(local(end)) - (axisLimit - 0.04*yRange);
        if overflow > 0
            yText(local) = yText(local) - overflow;
        end

        underflow = (-axisLimit + 0.04*yRange) - yText(local(1));
        if underflow > 0
            yText(local) = yText(local) + underflow;
        end
    end

    for i = 1:numel(labelIdx)
        idx = labelIdx(i);

        if S_theta(idx) >= 0
            hAlign = 'left';
        else
            hAlign = 'right';
        end

        line([S_theta(idx), xText(i)], [S_corr(idx), yText(i)], ...
            'Color', [0.35 0.35 0.35], ...
            'LineWidth', 0.55, ...
            'HandleVisibility', 'off');

        text(xText(i), yText(i), ...
            sprintf('%s %s', eiTags{idx}, connNames{idx}), ...
            'FontSize', 8.3, ...
            'FontWeight', 'bold', ...
            'Interpreter', 'none', ...
            'HorizontalAlignment', hAlign, ...
            'VerticalAlignment', 'middle', ...
            'BackgroundColor', 'w', ...
            'Margin', 1.5);
    end
end

%% plot PCA trajectory
function plot_pca_trajectories(allScales, allIterations, allLosses, conditionLabels, rowMode)
    nCond = numel(allScales);

    X = [];
    caseId = [];
    iterId = [];
    lossId = [];

    for k = 1:nCond
        Xk = safe_log2(allScales{k});

        validRows = all(isfinite(Xk), 2);
        Xk = Xk(validRows, :);
        iterK = allIterations{k}(validRows);
        lossK = allLosses{k}(validRows);

        nRowsK = size(Xk, 1);

        X = [X; Xk]; %#ok<AGROW>
        caseId = [caseId; k * ones(nRowsK, 1)]; %#ok<AGROW>
        iterId = [iterId; iterK(:)]; %#ok<AGROW>
        lossId = [lossId; lossK(:)]; %#ok<AGROW>
    end

    if size(X, 1) < 3
        error('PCA requires at least 3 valid rows across all NM output files.');
    end

    % Remove non-informative parameters before PCA.
    colStd = std(X, 0, 1, 'omitnan');
    validCols = isfinite(colStd) & (colStd > 0);

    if nnz(validCols) < 2
        error('PCA requires at least two non-constant scaling-factor dimensions.');
    end

    Xpca = X(:, validCols);

    % MATLAB built-in PCA:
    % Rows = optimization states.
    % Columns = connection-level log2(w^n/w^s) values.
    [~, score, ~, ~, explained] = pca(Xpca, 'Centered', true);

    colors = lines(nCond);
    hold on;

    startPoints = NaN(nCond, 2);

    for k = 1:nCond
        idx = find(caseId == k);
        if isempty(idx)
            continue;
        end

        startIdx = idx(1);

        switch lower(strtrim(rowMode))
            case 'last'
                finalIdx = idx(end);
            case 'min_loss'
                [~, localMinIdx] = min(lossId(idx));
                finalIdx = idx(localMinIdx);
            otherwise
                error('Unknown rowMode: %s. Use ''last'' or ''min_loss''.', rowMode);
        end

        startPoints(k, :) = score(startIdx, 1:2);

        plot(score(idx, 1), score(idx, 2), '-o', ...
            'LineWidth', 1.2, ...
            'MarkerSize', 3.2, ...
            'Color', colors(k, :), ...
            'DisplayName', conditionLabels{k});

        plot(score(finalIdx, 1), score(finalIdx, 2), 's', ...
            'MarkerSize', 10, ...
            'LineWidth', 1.4, ...
            'Color', colors(k, :), ...
            'MarkerFaceColor', colors(k, :), ...
            'HandleVisibility', 'off');

        text(score(finalIdx, 1), score(finalIdx, 2), ...
            sprintf('  end: iter %g', iterId(finalIdx)), ...
            'Color', colors(k, :), ...
            'FontSize', 9, ...
            'FontWeight', 'bold', ...
            'Interpreter', 'none');
    end

    commonStart = mean(startPoints, 1, 'omitnan');

    plot(commonStart(1), commonStart(2), 'kp', ...
        'MarkerSize', 16, ...
        'LineWidth', 1.8, ...
        'MarkerFaceColor', 'y', ...
        'DisplayName', 'Common start');

    text(commonStart(1), commonStart(2), '  start: all scale = 1', ...
        'Color', 'k', ...
        'FontSize', 10, ...
        'FontWeight', 'bold', ...
        'Interpreter', 'none');

    xlabel(sprintf('PC1 (%.1f%%)', explained(1)));
    ylabel(sprintf('PC2 (%.1f%%)', explained(2)));

    legend('Location', 'best', 'Interpreter', 'none');
    grid on;
    box on;

    text(0.02, 0.02, ...
        sprintf('Yellow star = common start; filled square = selected final point (%s)', rowMode), ...
        'Units', 'normalized', ...
        'FontSize', 9, ...
        'Interpreter', 'none', ...
        'BackgroundColor', 'w');
end

%% plot PCA trajectory of log(wn/mean wn)

function plot_pca_relative_to_mean_wn(allScales, allIterations, allLosses, averagedScales, conditionLabels, rowMode)
    nCond = numel(allScales);

    X = [];
    caseId = [];
    iterId = [];
    lossId = [];

    for k = 1:nCond
        % Key difference from Figure 5:
        % Figure 6 uses log2(w^n / mean_4(w^n)), not log2(w^n / w^s).
        Xk = safe_log2(allScales{k} ./ averagedScales);

        validRows = all(isfinite(Xk), 2);
        Xk = Xk(validRows, :);
        iterK = allIterations{k}(validRows);
        lossK = allLosses{k}(validRows);

        nRowsK = size(Xk, 1);

        X = [X; Xk]; %#ok<AGROW>
        caseId = [caseId; k * ones(nRowsK, 1)]; %#ok<AGROW>
        iterId = [iterId; iterK(:)]; %#ok<AGROW>
        lossId = [lossId; lossK(:)]; %#ok<AGROW>
    end

    if size(X, 1) < 3
        error('PCA requires at least 3 valid rows across all NM output files.');
    end

    % Add mean final w^n as a reference point.
    % log2(mean_4(w^n) / mean_4(w^n)) = 0.
    Xmean = zeros(1, size(X, 2));
    Xall = [X; Xmean];

    % Remove non-informative parameters before PCA.
    colStd = std(Xall, 0, 1, 'omitnan');
    validCols = isfinite(colStd) & (colStd > 0);

    if nnz(validCols) < 2
        error('PCA requires at least two non-constant scaling-factor dimensions.');
    end

    Xpca = Xall(:, validCols);

    [~, scoreAll, ~, ~, explained] = pca(Xpca, 'Centered', true);

    score = scoreAll(1:end-1, :);
    meanScore = scoreAll(end, 1:2);

    colors = lines(nCond);
    hold on;

    for k = 1:nCond
        idx = find(caseId == k);
        if isempty(idx)
            continue;
        end

        switch lower(strtrim(rowMode))
            case 'last'
                finalIdx = idx(end);
            case 'min_loss'
                [~, localMinIdx] = min(lossId(idx));
                finalIdx = idx(localMinIdx);
            otherwise
                error('Unknown rowMode: %s. Use ''last'' or ''min_loss''.', rowMode);
        end

        % Actual NM trajectory, expressed relative to mean final w^n.
        plot(score(idx, 1), score(idx, 2), '-o', ...
            'LineWidth', 1.1, ...
            'MarkerSize', 3.0, ...
            'Color', colors(k, :), ...
            'DisplayName', conditionLabels{k});

        % Direct line from mean final w^n to each final optimized solution.
        plot([meanScore(1), score(finalIdx, 1)], ...
             [meanScore(2), score(finalIdx, 2)], '--', ...
             'LineWidth', 1.8, ...
             'Color', colors(k, :), ...
             'HandleVisibility', 'off');

        % Final selected point.
        plot(score(finalIdx, 1), score(finalIdx, 2), 's', ...
            'MarkerSize', 10, ...
            'LineWidth', 1.4, ...
            'Color', colors(k, :), ...
            'MarkerFaceColor', colors(k, :), ...
            'HandleVisibility', 'off');

        text(score(finalIdx, 1), score(finalIdx, 2), ...
            sprintf('  final: iter %g', iterId(finalIdx)), ...
            'Color', colors(k, :), ...
            'FontSize', 9, ...
            'FontWeight', 'bold', ...
            'Interpreter', 'none');
    end

    % Mean optimized solution reference point.
    plot(meanScore(1), meanScore(2), 'kp', ...
        'MarkerSize', 16, ...
        'LineWidth', 1.8, ...
        'MarkerFaceColor', 'y', ...
        'DisplayName', 'mean_4(w^n)');

    text(meanScore(1), meanScore(2), '  mean_4(w^n)', ...
        'Color', 'k', ...
        'FontSize', 10, ...
        'FontWeight', 'bold', ...
        'Interpreter', 'none');

    xlabel(sprintf('PC1 (%.1f%%)', explained(1)));
    ylabel(sprintf('PC2 (%.1f%%)', explained(2)));

    legend('Location', 'best', 'Interpreter', 'none');
    grid on;
    box on;

    text(0.02, 0.02, ...
        sprintf('Solid line = NM trajectory; dashed line = mean_4(w^n) to final solution; value = log2(w^n / mean_4(w^n))'), ...
        'Units', 'normalized', ...
        'FontSize', 9, ...
        'Interpreter', 'none', ...
        'BackgroundColor', 'w');
end




function cmap = blue_white_red(n)
    if nargin < 1
        n = 256;
    end

    n1 = floor(n/2);
    n2 = n - n1;

    blue = [0.20 0.35 0.75];
    white = [1.00 1.00 1.00];
    red = [0.75 0.25 0.20];

    cmap1 = [linspace(blue(1), white(1), n1)', ...
             linspace(blue(2), white(2), n1)', ...
             linspace(blue(3), white(3), n1)'];

    cmap2 = [linspace(white(1), red(1), n2)', ...
             linspace(white(2), red(2), n2)', ...
             linspace(white(3), red(3), n2)'];

    cmap = [cmap1; cmap2];
end
