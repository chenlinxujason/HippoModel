clear; clc; close all;
initOAT;

%% CorrPSD_analysis.m
% Figure 1: DGGC raster/correlation/PSD comparison from the original script.
% Figure 2A: connection-wise log2(w^n/mean_4(w^n)) heatmap, split by excitatory vs inhibitory source.
% Figure 3: connection association with achieved beta/correlation metrics.
% Figure 4: removed; separate beta/correlation bar plots are replaced by Figure 3.
% Figure 5D: PCA trajectory of network-level weight changes.
%
% Notation:
%   NM output values are scaling factors.
%   baselineWt: designed baseline synaptic weight from the C++ map.
%   actual weight w = baselineWt * scaling factor.
%   Figures 2, 3, 6, 7, 8, and 9 use log2(w/mean_4(w^n)).
%   PSD uses external build_global_pop_timeseries.m and compute_psd.m only.

%% -------------------- Plot controls --------------------
alp = 0.6;
low = 10000; up = 20000;          % ms window 10000 20000
tickStep = 5000;
myTicks = low:tickStep:up;
myTickLabels_s = myTicks/1000;

sz = 5;                           % scatter marker size
title_size = 13;

%% -------------------- Load spike data for Figure 1 --------------------
locsDGGC = 'locs_DGGC.dat';

% Four DGGC datasets for Figure 1
datasetFiles = { ...
    '../results/spk_DG_GC_lowCorr_lowBeta.dat', ...
    '../results/spk_DG_GC_lowCorr_highBeta.dat', ...
    '../results/spk_DG_GC_highCorr_lowBeta.dat', ...
    '../results/spk_DG_GC_highCorr_highBeta.dat'};

datasetTitles = { ...
    'Low Corr, Low Beta', ...
    'Low Corr, High Beta', ...
    'High Corr, Low Beta', ...
    'High Corr, High Beta'};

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
% Match the current C++ optimization definition: beta = 9-21 Hz; reference = 1-60 Hz.
targetBand = [9 21];     % Hz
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
    % Match the C++ NM window convention: [low, up), fixed 5 ms bins.
    % build_global_pop_timeseries.m sets its bin range from min/max(spkT),
    % so add two NaN-y anchors to force the same fixed window without
    % contributing fake spikes to any DV slice.
    spkT_psd = [D(k).spkT_win(:); low; up - eps(up)];
    spkY_psd = [D(k).spkY_win(:); NaN; NaN];

    [D(k).xPop, D(k).fs] = build_global_pop_timeseries( ...
        spkT_psd, spkY_psd, edgesY, binMS);

    % Use the external compute_psd.m helper. Do not use a local PSD helper.
    [D(k).fPSD, D(k).Pxx] = compute_psd(D(k).xPop, D(k).fs);

    % C++ RhythmRatio-style exact band integration using linear interpolation
    % at the band boundaries. This avoids the old MATLAB bin-mask trapz
    % approximation and matches the C++ beta ratio more closely.
    D(k).betaRatio = NaN;
    if ~isempty(D(k).fPSD) && ~isempty(D(k).Pxx)
        f = D(k).fPSD(:);
        P = D(k).Pxx(:);

        if numel(f) == numel(P) && numel(f) >= 2
            bandLimits = [targetBand; refBand];
            bandPower = NaN(1, 2);
            nyq = D(k).fs / 2;

            for bb = 1:2
                f1 = max(bandLimits(bb, 1), 0);
                f2 = min(bandLimits(bb, 2), nyq);

                if f2 <= f1
                    continue;
                end

                acc = 0;
                for jj = 1:(numel(f) - 1)
                    fk = f(jj);
                    fk1 = f(jj + 1);

                    if fk1 < f1 || fk > f2 || fk1 <= fk
                        continue;
                    end

                    a = max(fk, f1);
                    b = min(fk1, f2);

                    if b <= a
                        continue;
                    end

                    pk = P(jj);
                    pk1 = P(jj + 1);

                    if ~isfinite(pk) || ~isfinite(pk1)
                        continue;
                    end

                    Pa = pk  + (a - fk) * (pk1 - pk) / (fk1 - fk);
                    Pb = pk  + (b - fk) * (pk1 - pk) / (fk1 - fk);
                    acc = acc + 0.5 * (Pa + Pb) * (b - a);
                end

                bandPower(bb) = acc;
            end

            if isfinite(bandPower(2)) && bandPower(2) > 0
                D(k).betaRatio = bandPower(1) / bandPower(2);
                if isfinite(D(k).betaRatio)
                    D(k).betaRatio = max(0, min(1, D(k).betaRatio));
                end
            end
        end
    end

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
clf(fig1);

set(fig1, ...
    'Name', 'Figure 1: DGGC activity comparison', ...
    'Position', [30 20 1800 1200], ...
    'Color', 'w');

% Layout:
% columns 1-2: raster
% column 3   : pairwise CC
% column 4   : correlation distribution
% column 5   : PSD
nR = nCond;
nC = 5;

Raster_low = 15500;
Raster_up = 17500;
RasterStep = 500;
RasterTicks = Raster_low:RasterStep:Raster_up;
RasterTickLabels_s = RasterTicks / 1000;

%% -------------------- Shared PSD y-axis limits --------------------
% A logarithmic y-axis cannot include zero.
allPositivePSD = [];

for kk = 1:nCond
    validPSD = ...
        isfinite(D(kk).fPSD) & ...
        isfinite(D(kk).Pxx) & ...
        D(kk).fPSD > 0 & ...
        D(kk).Pxx > 0 & ...
        D(kk).fPSD >= 0.1 & ...
        D(kk).fPSD <= 60;

    allPositivePSD = [allPositivePSD; D(kk).Pxx(validPSD)]; %#ok<AGROW>
end

if isempty(allPositivePSD)
    psdYMin = 1e-6;
else
    psdYMin = 10^floor(log10(min(allPositivePSD)));
    psdYMin = max(psdYMin, 1e-6);
end

psdYMax = 0.15;

if psdYMin >= psdYMax
    psdYMin = psdYMax / 1000;
end

%% -------------------- Plot all four conditions --------------------
for k = 1:nCond
    rowStart = (k - 1) * nC;

    rasterIdx = [rowStart + 1, rowStart + 2];
    pairwiseCCIdx = rowStart + 3;
    corrDistIdx = rowStart + 4;
    psdIdx = rowStart + 5;

    %% -------------------- Columns 1-2: Raster --------------------
    axRaster = subplot(nR, nC, rasterIdx);

    scatter( ...
        D(k).spkT_win, ...
        D(k).spkY_win, ...
        sz, ...
        'k', ...
        'filled');

    alpha(0.45);

    ylabel(D(k).title, ...
        'FontSize', title_size, ...
        'FontWeight', 'bold', ...
        'Interpreter', 'none');

    xlim([Raster_low Raster_up]);
    ylim([ymin ymax]);

    set(axRaster, ...
        'XTick', RasterTicks);

    if k == nCond
        xlabel('Time (s)');
        set(axRaster, ...
            'XTickLabel', RasterTickLabels_s);
    else
        xlabel('');
        set(axRaster, ...
            'XTickLabel', []);
    end

    box on;

    %% -------------------- Column 3: Pairwise CC --------------------
    axCC = subplot(nR, nC, pairwiseCCIdx);

    imagesc( ...
        D(k).lagAxis, ...
        D(k).distAxis, ...
        abs(D(k).CCd));

    axis xy;
    caxis(climAbs);

    xlim([-1000 1000]);
    ylim([-5 5]);

    if k == 1
        title('|CC|(distance, lag)', ...
            'FontSize', title_size, ...
            'FontWeight', 'bold', ...
            'Interpreter', 'none');
    end

    % No pairwise-CC y-axis label.
    ylabel('');

    if k == nCond
        xlabel('Lag (ms)');
    else
        xlabel('');
        set(axCC, 'XTickLabel', []);
    end

    cb = colorbar;
    cb.Label.String = '|CC|';
    cb.FontSize = 8;

    box on;

    %% -------------------- Column 4: Correlation distribution --------------------
    axCorr = subplot(nR, nC, corrDistIdx);

    h = histogram(D(k).valsR, 20);
    E = h.BinEdges;
    V = h.Values;
    delete(h);

    hold on;

    xh = repelem(E, 2);
    yh = [0, repelem(V, 2), 0];

    fill( ...
        xh, ...
        yh, ...
        [0.7 0.7 0.7], ...
        'EdgeColor', 'none');

    plot( ...
        xh, ...
        yh, ...
        'k', ...
        'LineWidth', 1.0);

    xlim([0 0.8]);
    ylim([0 30]);

    ylabel('Count');

    if k == 1
        title('Correlation Distribution', ...
            'FontSize', title_size, ...
            'FontWeight', 'bold', ...
            'Interpreter', 'none');
    end

    if k == nCond
        xlabel('|corr|');
    else
        xlabel('');
        set(axCorr, 'XTickLabel', []);
    end

    lgd = legend( ...
        sprintf('Mean %.3f', D(k).meanR), ...
        'Location', 'northeast', ...
        'FontSize', 6, ...
        'Box', 'off');

    lgd.ItemTokenSize = [8 8];

    box on;

    %% -------------------- Column 5: PSD --------------------
    axPSD = subplot(nR, nC, psdIdx);
    hold(axPSD, 'on');

    set(axPSD, ...
        'XScale', 'log', ...
        'YScale', 'log');

    xlim(axPSD, [0.198 60]);
    ylim(axPSD, [0.001 psdYMax]);

    % Grey shaded beta-frequency region.
    patch( ...
        axPSD, ...
        [targetBand(1), targetBand(2), targetBand(2), targetBand(1)], ...
        [psdYMin, psdYMin, psdYMax, psdYMax], ...
        [0.85 0.85 0.85], ...
        'EdgeColor', 'none', ...
        'FaceAlpha', 0.6, ...
        'HandleVisibility', 'off');

    validPSD = ...
        isfinite(D(k).fPSD) & ...
        isfinite(D(k).Pxx) & ...
        D(k).fPSD > 0 & ...
        D(k).Pxx > 0;

    hPSD = plot( ...
        axPSD, ...
        D(k).fPSD(validPSD), ...
        D(k).Pxx(validPSD), ...
        'k', ...
        'LineWidth', 1.2);

    if k == 1
        title('Normalized PSD', ...
            'FontSize', title_size, ...
            'FontWeight', 'bold', ...
            'Interpreter', 'none');
    end

    ylabel('');

    if k == nCond
        xlabel('Frequency (Hz)');
    else
        xlabel('');
        set(axPSD, 'XTickLabel', []);
    end

    legend( ...
        hPSD, ...
        sprintf('beta ratio = %.3f', D(k).betaRatio), ...
        'Location', 'best', ...
        'FontSize', 8);

    box on;
end

%% -------------------- Common raster y-axis label --------------------
annotation(fig1, 'textbox', ...
    [0.002 0.40 0.025 0.20], ...
    'String', 'Dorsal-Ventral (mm)', ...
    'EdgeColor', 'none', ...
    'HorizontalAlignment', 'center', ...
    'VerticalAlignment', 'middle', ...
    'FontSize', 13, ...
    'FontWeight', 'bold', ...
    'Rotation', 90);

%% ==================== Network-level weight-change analysis ====================
% Directory containing the four Nelder-Mead output files.
nmOutputDir = fullfile(getenv('HOME'), 'CARLsim', 'projects', 'largescalemodel');

nmFileNames = { ...
    'nelder_mead_output(DG,scale500)_lowCorr_lowBeta.txt', ...
    'nelder_mead_output(DG,scale500)_lowCorr_highBeta.txt', ...
    'nelder_mead_output(DG,scale500)_highCorr_lowBeta.txt', ...
    'nelder_mead_output(DG,scale500)_highCorr_highBeta.txt'};

nmFiles = cellfun(@(f) fullfile(nmOutputDir, f), nmFileNames, 'UniformOutput', false);

conditionLabels = { ...
    'Low Corr / Low Beta', ...
    'Low Corr / High Beta', ...
    'High Corr / Low Beta', ...
    'High Corr / High Beta'};

conditionLabelsShort = { ...
    'LowC-LowB', ...
    'LowC-HighB', ...
    'HighC-LowB', ...
    'HighC-HighB'};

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

finalScales = NM.finalScales;       % nCond x 67; each value is a scaling factor from the NM txt file
finalLoss   = NM.finalLoss(:);      % nCond x 1
finalIter   = NM.finalIter(:);      % nCond x 1

% Convert NM scaling factors into actual CARLsim synaptic weights.
% Actual weight for each connection: w = baselineWt * scalingFactor.
baselineWtVec = get_dg_baseline_weight_vector(DGConnectionNames);  % 1 x 67, aligned with DGConnectionNames
finalWeights  = scale_to_actual_weights(finalScales, baselineWtVec); % nCond x 67
averagedWeights = mean(finalWeights, 1);                             % 1 x 67

% Use actual synaptic weights for the normalized weight-change analysis.
% Because normalization is done within each connection, baselineWt cancels
% numerically in this specific ratio; however, using finalWeights here keeps
% the code semantically correct and prevents mistakes in raw-weight analyses.
DeltaFinal = safe_log2(bsxfun(@rdivide, finalWeights, averagedWeights)).';    % 67 x nCond; log2(w^n/mean_4(w^n))

[sourceNames, targetNames, isExcSource, eiTags] = classify_connections(DGConnectionNames);

fprintf('\n===== Network-level weight-change summary =====\n');
for k = 1:nCond
    fprintf('%-24s: selected iteration = %g, total loss = %.6g\n', ...
        conditionLabels{k}, finalIter(k), finalLoss(k));
end
fprintf('NM txt columns are scaling factors; actual synaptic weight = baselineWt * scaling factor.\n');
fprintf('Figures 2, 3, 6, 7, 8, and 9 use log2(actual w^n / mean_4(actual w^n)).\n');
fprintf('Figure 5 uses log2(actual weight) PCA trajectory.\n');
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

%% ==================== FIGURE 3: connection association with achieved beta/correlation ====================
% Goal:
%   Identify which DG connection-scaling parameters are most associated with
%   achieved beta ratio and achieved DG correlation across logged NM states.
%
% Important:
%   This is NOT an iteration-trajectory plot. The iteration logs are used only
%   as samples to fit a descriptive, regularized association model:
%       log2(w / mean_4(w^n))  ->  achieved beta ratio / achieved corr metric
%
%   Because samples from the same NM run are correlated, interpret the result
%   as exploratory pathway ranking, not causal evidence and not independent
%   machine-learning generalization.
%
% The previous behavior-space trajectory figure is kept below as commented
% code for reference, but Figure 3 now shows connection-level association.

%{
%% Previous Figure 3: beta-correlation behavior-space trajectories
% This version plotted achieved beta ratio vs. DG correlation across all
% iterations. It was visually confusing because many trajectory lines overlap.
%
% BehaviorMetrics = read_coef_corr_metric_logs( ...
%     betaMetricFiles, ...
%     corrMetricFiles, ...
%     finalIter, ...
%     conditionLabels, ...
%     conditionLabelsShort);
%
% fig3 = figure(3);
% set(fig3, 'Name', 'Figure 3: beta-correlation behavior-space trajectories', ...
%     'Position', [130 90 1450 620], 'Color', 'w');
%
% plot_coef_corr_behavior_trajectories( ...
%     BehaviorMetrics, ...
%     conditionLabelsShort, ...
%     targetBand, ...
%     refBand, ...
%     betaDecisionBoundary, ...
%     corrDecisionBoundary, ...
%     finalRowMode);
%}

% Metric/error logs for the four regimes. Edit these names only if your
% saved files use different capitalization or naming.
betaMetricFileNames = { ...
    'DG_betaR_and_Error(scale500)_lowCorr_lowBeta.txt', ...
    'DG_betaR_and_Error(scale500)_lowCorr_highBeta.txt', ...
    'DG_betaR_and_Error(scale500)_highCorr_lowBeta.txt', ...
    'DG_betaR_and_Error(scale500)_highCorr_highBeta.txt'};

corrMetricFileNames = { ...
    'DG_Corr_and_Error(scale500)_lowCorr_lowBeta.txt', ...
    'DG_Corr_and_Error(scale500)_lowCorr_highBeta.txt', ...
    'DG_Corr_and_Error(scale500)_highCorr_lowBeta.txt', ...
    'DG_Corr_and_Error(scale500)_highCorr_highBeta.txt'};

betaMetricFiles = cellfun(@(f) fullfile(nmOutputDir, f), betaMetricFileNames, 'UniformOutput', false);
corrMetricFiles  = cellfun(@(f) fullfile(nmOutputDir, f), corrMetricFileNames,  'UniformOutput', false);

metricFiles = [betaMetricFiles(:); corrMetricFiles(:)];
metricExists = cellfun(@isfile, metricFiles);
if any(~metricExists)
    missingMetricFiles = metricFiles(~metricExists);
    error(['Missing beta/correlation metric log file(s):\n  %s\n\n', ...
           'Expected directory:\n  %s\n\n', ...
           'Edit betaMetricFileNames/corrMetricFileNames if your files use different names.'], ...
           strjoin(missingMetricFiles, '\n  '), nmOutputDir);
end

% Association model settings.
% Column 2 of DG_betaR/DG_Corr files is used as the response variable.
% Column 3 is percentage error and is not used here because error magnitude
% does not directly indicate whether the achieved behavior is high or low.
associationRidgeLambda = 1e-2;
associationBalanceSamplesAcrossRegimes = true;
associationTopKHeatmap = 20;
associationTopKLabels = 8;

AssocData = build_weight_behavior_association_dataset( ...
    NM, ...
    betaMetricFiles, ...
    corrMetricFiles, ...
    averagedWeights, ...
    baselineWtVec, ...
    conditionLabelsShort, ...
    associationBalanceSamplesAcrossRegimes);

AssocModel = fit_coef_corr_ridge_association( ...
    AssocData.X, ...
    AssocData.betaRatio, ...
    AssocData.corrValue, ...
    associationRidgeLambda, ...
    nConn);

associationImportance = hypot(AssocModel.coefBeta, AssocModel.coefCorr);
associationImportance(~isfinite(associationImportance)) = -Inf;
[~, topAssocIdxAll] = sort(associationImportance, 'descend');
topAssocIdxAll = topAssocIdxAll(isfinite(associationImportance(topAssocIdxAll)) & associationImportance(topAssocIdxAll) > -Inf);

topAssocIdxHeatmap = topAssocIdxAll(1:min(associationTopKHeatmap, numel(topAssocIdxAll)));
topAssocIdxLabels  = topAssocIdxAll(1:min(associationTopKLabels,  numel(topAssocIdxAll)));

fig3 = figure(3);
set(fig3, 'Name', 'Figure 3: connection association with achieved beta/correlation', ...
    'Position', [130 90 1450 680], 'Color', 'w');

plot_connection_behavior_association( ...
    AssocModel.coefBeta, ...
    AssocModel.coefCorr, ...
    DGConnectionNames, ...
    eiTags, ...
    isExcSource, ...
    topAssocIdxLabels, ...
    topAssocIdxHeatmap, ...
    associationRidgeLambda);

fprintf('\n===== Connection association summary =====\n');
fprintf('Figure 3 uses logged NM weight states and metric values, but does not plot iteration trajectories.\n');
fprintf('Feature: log2(actual w / mean_4(actual w^n)) across 67 DG connections.\n');
fprintf('Response 1: achieved beta ratio from DG_betaR_and_Error column 2.\n');
fprintf('Response 2: achieved DG correlation metric from DG_Corr_and_Error column 2.\n');
fprintf('Samples used after balancing: %d total; %d per regime.\n', ...
    size(AssocData.X, 1), AssocData.nUsePerRegime);
fprintf('Ridge lambda: %.4g. Coefficients are standardized association coefficients.\n', ...
    associationRidgeLambda);
fprintf('Top connection associations by sqrt(coef_beta^2 + coef_corr^2):\n');
for ii = 1:numel(topAssocIdxHeatmap)
    idx = topAssocIdxHeatmap(ii);
    fprintf('%2d. %-20s  coef_beta = %+8.4f  coef_corr = %+8.4f  importance = %.4f\n', ...
        ii, DGConnectionNames{idx}, AssocModel.coefBeta(idx), AssocModel.coefCorr(idx), associationImportance(idx));
end
fprintf('==========================================\n');


%% ==================== FIGURE 5: PCA relative to mean final w^n ====================
fig5 = figure(5);
set(fig5, 'Name', 'Figure 6: PCA of log2(actual w^n / mean_4(actual w^n))', ...
    'Position', [320 220 900 720], 'Color', 'w');

plot_pca_relative_to_mean_wn( ...
    NM.allScales, ...
    NM.allIterations, ...
    NM.allLosses, ...
    averagedWeights, ...
    baselineWtVec, ...
    conditionLabels, ...
    finalRowMode);

title('PCA of actual-weight deviations from mean optimized solution', ...
    'FontWeight', 'bold', 'Interpreter', 'none');

%% ==================== FIGURE 7: Parallel coordinates, all 67 connections ====================
% Each row = one optimized regime.
% Each column = one connection.
% Value = log2(w^n / mean_4(w^n)).
D_final = DeltaFinal.';   % nCond x 67

% fig7 = figure(7);
% set(fig7, 'Name', 'Figure 7: Parallel coordinates of all 67 average-normalized weights', ...
%     'Position', [120 80 1500 620], 'Color', 'w', );
% 
% regimeGroup = categorical(conditionLabelsShort(:), conditionLabelsShort, conditionLabelsShort);
% 
% parallelcoords(D_final, ...
%     'Group', regimeGroup, ...
%     'Labels', DGConnectionNames, ...
%     'LineWidth', 1.8);
% 
% title('Parallel coordinates of all 67 connections', ...
%     'FontWeight', 'bold', ...
%     'Interpreter', 'none');
% 
% ylabel('log2(w^n / mean_4(w^n))');
% grid on;
% box on;

fig7 = figure(7);
set(fig7, 'Name', 'Figure 7: Parallel coordinates of all 67 average-normalized weights', ...
    'Position', [120 80 1500 620], ...
    'Color', 'w');

regimeGroup = categorical(conditionLabelsShort(:), conditionLabelsShort, conditionLabelsShort);

parallelcoords(D_final, ...
    'Group', regimeGroup, ...
    'Labels', DGConnectionNames, ...
    'LineWidth', 1.8);

title('Parallel coordinates of all 67 average-normalized weights', ...
    'FontSize', 26, ...
    'FontWeight', 'bold', ...
    'Interpreter', 'none');

ylabel('log2(wn / mean_4(wn))', ...
    'FontSize', 24, ...
    'FontWeight', 'bold', ...
    'Interpreter', 'none');

set(gca, 'FontSize', 10);%, 'FontWeight', 'bold');

lgd = legend('show');
set(lgd, 'FontSize', 10);%, 'FontWeight', 'bold');

grid on;
box on;

% ax = gca;
% ax.FontSize = 7;
% ax.XTickLabelRotation = 70;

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




%% ==================== Helper functions ==================================

function AssocData = build_weight_behavior_association_dataset(NM, betaFiles, corrFiles, averagedWeights, baselineWtVec, conditionLabelsShort, balanceSamples)
    nCondLocal = numel(betaFiles);

    Xcell = cell(nCondLocal, 1);
    betaCell = cell(nCondLocal, 1);
    corrCell = cell(nCondLocal, 1);
    groupCell = cell(nCondLocal, 1);
    iterCell = cell(nCondLocal, 1);
    alignModes = cell(nCondLocal, 1);

    for kk = 1:nCondLocal
        betaLog = read_metric_error_file(betaFiles{kk});
        corrLog  = read_metric_error_file(corrFiles{kk});

        [Xk, betaValue, corrValue, iterK, alignMode] = align_nm_weights_with_behavior_logs( ...
            NM.allScales{kk}, ...
            NM.allIterations{kk}, ...
            betaLog, ...
            corrLog, ...
            averagedWeights, ...
            baselineWtVec);

        validRows = all(isfinite(Xk), 2) & isfinite(betaValue(:)) & isfinite(corrValue(:));
        Xk = Xk(validRows, :);
        betaValue = betaValue(validRows);
        corrValue = corrValue(validRows);
        iterK = iterK(validRows);

        if isempty(Xk)
            error('No valid aligned weight/metric rows for %s.', conditionLabelsShort{kk});
        end

        Xcell{kk} = Xk;
        betaCell{kk} = betaValue(:);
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
    betaRatio = [];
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
        betaRatio = [betaRatio; betaCell{kk}(idxUse)]; %#ok<AGROW>
        corrValue = [corrValue; corrCell{kk}(idxUse)]; %#ok<AGROW>
        groupId = [groupId; groupCell{kk}(idxUse)]; %#ok<AGROW>
        iteration = [iteration; iterCell{kk}(idxUse)]; %#ok<AGROW>
    end

    AssocData.X = X;
    AssocData.betaRatio = betaRatio(:);
    AssocData.corrValue = corrValue(:);
    AssocData.groupId = groupId(:);
    AssocData.iteration = iteration(:);
    AssocData.nRowsEachBeforeBalance = nRowsEach;
    AssocData.nUsePerRegime = nUse;
    AssocData.balanceSamplesAcrossRegimes = balanceSamples;
    AssocData.alignmentModes = alignModes;
end

function [X, betaValue, corrValue, iterOut, alignMode] = align_nm_weights_with_behavior_logs(nmScales, nmIterations, betaLog, corrLog, averagedWeights, baselineWtVec)
    nmIterations = nmIterations(:);
    weightAll = scale_to_actual_weights(nmScales, baselineWtVec);
    Xall = safe_log2(bsxfun(@rdivide, weightAll, averagedWeights));

    sameLength = numel(nmIterations) == numel(betaLog.iteration) && ...
                 numel(nmIterations) == numel(corrLog.iteration);

    if sameLength && all(nmIterations == betaLog.iteration(:)) && all(nmIterations == corrLog.iteration(:))
        X = Xall;
        betaValue = betaLog.value(:);
        corrValue = corrLog.value(:);
        iterOut = nmIterations;
        alignMode = 'row-wise-with-duplicate-iterations-preserved';
        return;
    end

    % Fallback: collapse repeated entries to the last row per iteration,
    % then align weights/beta/correlation by common iteration index.
    nmCollapsed = keep_last_weight_row_per_iteration(nmIterations, Xall);
    betaCollapsed = keep_last_metric_row_per_iteration(betaLog);
    corrCollapsed  = keep_last_metric_row_per_iteration(corrLog);

    [iterBeta, idxNM1, idxBeta] = intersect(nmCollapsed.iteration, betaCollapsed.iteration, 'stable');
    [iterOut, idxTmp, idxCorr] = intersect(iterBeta, corrCollapsed.iteration, 'stable');

    if isempty(iterOut)
        error('NM, beta, and correlation logs do not share any common iteration indices.');
    end

    idxNM = idxNM1(idxTmp);
    idxBeta = idxBeta(idxTmp);

    X = nmCollapsed.X(idxNM, :);
    betaValue = betaCollapsed.value(idxBeta);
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

function AssocModel = fit_coef_corr_ridge_association(X, betaRatio, corrValue, lambda, nConn)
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

    betaZ = zscore_response(betaRatio, 'beta ratio');
    corrZ = zscore_response(corrValue, 'correlation metric');

    coefBetaValid = ridge_beta_closed_form(Xz, betaZ, lambda);
    coefCorrValid = ridge_beta_closed_form(Xz, corrZ, lambda);

    coefBeta = NaN(nConn, 1);
    coefCorr = NaN(nConn, 1);
    coefBeta(validFeat) = coefBetaValid;
    coefCorr(validFeat) = coefCorrValid;

    yBetaHat = Xz * coefBetaValid;
    yCorrHat = Xz * coefCorrValid;

    AssocModel.coefBeta = coefBeta;
    AssocModel.coefCorr = coefCorr;
    AssocModel.validFeat = validFeat(:);
    AssocModel.lambda = lambda;
    AssocModel.betaR2 = compute_r2(betaZ, yBetaHat);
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

function plot_connection_behavior_association(coefBeta, coefCorr, connNames, eiTags, isExcSource, labelIdx, heatmapIdx, lambda)
    coefBeta = coefBeta(:);
    coefCorr = coefCorr(:);
    isExcSource = isExcSource(:);

    valid = isfinite(coefBeta) & isfinite(coefCorr);
    if nnz(valid) == 0
        error('No finite beta/correlation association coefficients to plot.');
    end

    tiledlayout(1, 2, 'TileSpacing', 'compact', 'Padding', 'compact');

    % ---------------- Panel A: 2D coefficient map ----------------
    nexttile;
    hold on;

    idxExc = valid & isExcSource;
    idxInh = valid & ~isExcSource;

    scatter(coefBeta(idxExc), coefCorr(idxExc), 70, ...
        'o', ...
        'filled', ...
        'MarkerFaceColor', [0.75 0.25 0.20], ...
        'MarkerEdgeColor', 'k', ...
        'LineWidth', 0.7, ...
        'DisplayName', 'Excitatory-source');

    scatter(coefBeta(idxInh), coefCorr(idxInh), 78, ...
        '^', ...
        'filled', ...
        'MarkerFaceColor', [0.20 0.35 0.75], ...
        'MarkerEdgeColor', 'k', ...
        'LineWidth', 0.7, ...
        'DisplayName', 'Inhibitory-source');

    xline(0, 'k-', 'LineWidth', 0.9, 'HandleVisibility', 'off');
    yline(0, 'k-', 'LineWidth', 0.9, 'HandleVisibility', 'off');

    maxAbs = max(abs([coefBeta(valid); coefCorr(valid)]), [], 'omitnan');
    if isempty(maxAbs) || ~isfinite(maxAbs) || maxAbs <= 0
        maxAbs = 1;
    end
    axisLimit = 1.15 * maxAbs;
    xlim([-axisLimit, axisLimit]);
    ylim([-axisLimit, axisLimit]);
    axis square;

    add_nonoverlap_labels(coefBeta, coefCorr, connNames, eiTags, labelIdx, axisLimit);

    xlabel('Association with achieved beta ratio, standardized ridge \beta', ...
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

    coefTop = [coefBeta(heatmapIdx), coefCorr(heatmapIdx)];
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
        'XTickLabel', {'Beta ratio', 'DG correlation'}, ...
        'YTick', 1:numel(rowLabels), ...
        'YTickLabel', rowLabels, ...
        'TickLabelInterpreter', 'none', ...
        'FontSize', 9);

    xtickangle(20);
    ylabel('Connection');
    title(sprintf('Top %d connection associations, ridge \lambda = %.3g', numel(heatmapIdx), lambda), ...
        'FontWeight', 'bold', 'Interpreter', 'none');
end


function BehaviorMetrics = read_coef_corr_metric_logs(betaFiles, corrFiles, selectedFinalIter, conditionLabels, conditionLabelsShort)
    nCondLocal = numel(betaFiles);
    BehaviorMetrics = struct([]);

    for kk = 1:nCondLocal
        betaLog = read_metric_error_file(betaFiles{kk});
        corrLog  = read_metric_error_file(corrFiles{kk});

        [iter, betaValue, betaErrPct, corrValue, corrErrPct, alignMode] = ...
            align_coef_corr_logs(betaLog, corrLog);

        selectedIdx = select_behavior_metric_index(iter, selectedFinalIter(kk));

        BehaviorMetrics(kk).conditionLabel = conditionLabels{kk};
        BehaviorMetrics(kk).conditionLabelShort = conditionLabelsShort{kk};
        BehaviorMetrics(kk).iteration = iter(:);
        BehaviorMetrics(kk).betaRatio = betaValue(:);
        BehaviorMetrics(kk).betaErrorPct = betaErrPct(:);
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

function [iter, betaValue, betaErrPct, corrValue, corrErrPct, alignMode] = align_coef_corr_logs(betaLog, corrLog)
    sameLength = numel(betaLog.iteration) == numel(corrLog.iteration);

    if sameLength && all(betaLog.iteration(:) == corrLog.iteration(:))
        iter = betaLog.iteration(:);
        betaValue = betaLog.value(:);
        betaErrPct = betaLog.errorPct(:);
        corrValue = corrLog.value(:);
        corrErrPct = corrLog.errorPct(:);
        alignMode = 'row-wise';
        return;
    end

    % Fallback: if the two logs are not row-aligned, keep the last recorded
    % value for each iteration and align by common iteration index.
    betaCollapsed = keep_last_metric_row_per_iteration(betaLog);
    corrCollapsed  = keep_last_metric_row_per_iteration(corrLog);

    [commonIter, idxBeta, idxCorr] = intersect(betaCollapsed.iteration, corrCollapsed.iteration, 'stable');

    if isempty(commonIter)
        error('Beta and correlation metric logs do not share any common iteration indices.');
    end

    iter = commonIter(:);
    betaValue = betaCollapsed.value(idxBeta);
    betaErrPct = betaCollapsed.errorPct(idxBeta);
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

function plot_coef_corr_behavior_trajectories(BehaviorMetrics, conditionLabelsShort, targetBand, refBand, betaBoundary, corrBoundary, finalRowMode)
    nCondLocal = numel(BehaviorMetrics);
    colors = lines(nCondLocal);

    allBeta = [];
    allCorr = [];
    allBetaErr = [];
    allCorrErr = [];

    tiledlayout(1, 2, 'TileSpacing', 'compact', 'Padding', 'compact');

    % ---------------- Panel A: achieved behavior/output space ----------------
    nexttile;
    hold on;

    for kk = 1:nCondLocal
        beta = BehaviorMetrics(kk).betaRatio(:);
        corrVal = BehaviorMetrics(kk).corrValue(:);
        iter = BehaviorMetrics(kk).iteration(:);
        finalIdx = BehaviorMetrics(kk).selectedIndex;

        valid = isfinite(beta) & isfinite(corrVal);
        beta = beta(valid);
        corrVal = corrVal(valid);
        iter = iter(valid);

        if isempty(beta)
            warning('No valid beta/correlation metric rows for %s.', conditionLabelsShort{kk});
            continue;
        end

        finalIdxValid = find(iter == BehaviorMetrics(kk).iteration(finalIdx), 1, 'last');
        if isempty(finalIdxValid)
            finalIdxValid = numel(beta);
        end

        plot(beta, corrVal, '-o', ...
            'Color', colors(kk, :), ...
            'LineWidth', 1.2, ...
            'MarkerSize', 3.0, ...
            'DisplayName', conditionLabelsShort{kk});

        plot(beta(1), corrVal(1), 'o', ...
            'Color', colors(kk, :), ...
            'MarkerFaceColor', 'w', ...
            'MarkerSize', 7.0, ...
            'LineWidth', 1.2, ...
            'HandleVisibility', 'off');

        plot(beta(finalIdxValid), corrVal(finalIdxValid), 's', ...
            'Color', colors(kk, :), ...
            'MarkerFaceColor', colors(kk, :), ...
            'MarkerSize', 8.5, ...
            'LineWidth', 1.4, ...
            'HandleVisibility', 'off');

        text(beta(finalIdxValid), corrVal(finalIdxValid), ...
            sprintf('  %s', conditionLabelsShort{kk}), ...
            'Color', colors(kk, :), ...
            'FontSize', 9, ...
            'FontWeight', 'bold', ...
            'Interpreter', 'none');

        allBeta = [allBeta; beta(:)]; %#ok<AGROW>
        allCorr = [allCorr; corrVal(:)]; %#ok<AGROW>
    end

    if ~isempty(betaBoundary) && isfinite(betaBoundary)
        xline(betaBoundary, 'k--', 'LineWidth', 1.0, 'HandleVisibility', 'off');
    end
    if ~isempty(corrBoundary) && isfinite(corrBoundary)
        yline(corrBoundary, 'k--', 'LineWidth', 1.0, 'HandleVisibility', 'off');
    end

    xlabel(sprintf('Beta ratio: PSD area %.3g-%.3g Hz / %.3g-%.3g Hz', ...
        targetBand(1), targetBand(2), refBand(1), refBand(2)));
    ylabel('DG correlation metric');
    title('Achieved beta-correlation behavior space', ...
        'FontWeight', 'bold', 'Interpreter', 'none');
    legend('Location', 'best', 'Interpreter', 'none');
    grid on;
    box on;
    pad_axis_limits(allBeta, allCorr);

    % ---------------- Panel B: objective-error space ----------------
    nexttile;
    hold on;

    for kk = 1:nCondLocal
        betaErr = BehaviorMetrics(kk).betaErrorPct(:);
        corrErr = BehaviorMetrics(kk).corrErrorPct(:);
        iter = BehaviorMetrics(kk).iteration(:);
        finalIdx = BehaviorMetrics(kk).selectedIndex;

        valid = isfinite(betaErr) & isfinite(corrErr);
        betaErr = betaErr(valid);
        corrErr = corrErr(valid);
        iter = iter(valid);

        if isempty(betaErr)
            continue;
        end

        finalIdxValid = find(iter == BehaviorMetrics(kk).iteration(finalIdx), 1, 'last');
        if isempty(finalIdxValid)
            finalIdxValid = numel(betaErr);
        end

        plot(betaErr, corrErr, '-o', ...
            'Color', colors(kk, :), ...
            'LineWidth', 1.2, ...
            'MarkerSize', 3.0, ...
            'DisplayName', conditionLabelsShort{kk});

        plot(betaErr(finalIdxValid), corrErr(finalIdxValid), 's', ...
            'Color', colors(kk, :), ...
            'MarkerFaceColor', colors(kk, :), ...
            'MarkerSize', 8.5, ...
            'LineWidth', 1.4, ...
            'HandleVisibility', 'off');

        allBetaErr = [allBetaErr; betaErr(:)]; %#ok<AGROW>
        allCorrErr = [allCorrErr; corrErr(:)]; %#ok<AGROW>
    end

    xlabel('Beta percentage error (%)');
    ylabel('Correlation percentage error (%)');
    title(sprintf('Objective-error space, selected final point = %s', finalRowMode), ...
        'FontWeight', 'bold', 'Interpreter', 'none');
    legend('Location', 'best', 'Interpreter', 'none');
    grid on;
    box on;
    pad_axis_limits(allBetaErr, allCorrErr);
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
    m  = (t >= low) & (t < up);
    t2 = t(m);
    y2 = y(m);
    id2 = id(m);
end

function baselineWtVec = get_dg_baseline_weight_vector(connNames)
    % Baseline weights must match the C++ baselineWts map used to generate the NM scaling factors.
    keys = { ...
        'LEC_DGGC', 'LEC_DGAAC', 'LEC_DGBC', 'LEC_DGBCCCK', 'LEC_DGHICAP', 'LEC_DGMOPP', 'LEC_DGTML', ...
        'MEC_DGGC', 'MEC_DGAAC', 'MEC_DGBC', 'MEC_DGBCCCK', 'MEC_DGHICAP', 'MEC_DGMOPP', 'MEC_DGTML', ...
        'DGGC_DGMC', 'DGGC_DGAAC', 'DGGC_DGBC', 'DGGC_DGHICAP', 'DGGC_DGHIPP', ...
        'DGMC_DGGC', 'DGMC_DGMC', 'DGMC_DGAAC', 'DGMC_DGBC', 'DGMC_DGHICAP', 'DGMC_DGHIPP', ...
        'DGAAC_DGGC', 'DGAAC_DGMC', 'DGAAC_DGBCCCK', ...
        'DGBC_DGGC', 'DGBC_DGAAC', 'DGBC_DGBC', 'DGBC_DGBCCCK', 'DGBC_DGHICAP', ...
        'DGBCCCK_DGGC', 'DGBCCCK_DGAAC', 'DGBCCCK_DGBC', 'DGBCCCK_DGBCCCK', 'DGBCCCK_DGHICAP', ...
        'DGHICAP_DGGC', 'DGHICAP_DGAAC', 'DGHICAP_DGBC', 'DGHICAP_DGBCCCK', 'DGHICAP_DGHICAP', 'DGHICAP_DGTML', ...
        'DGHIPP_DGGC', 'DGHIPP_DGAAC', 'DGHIPP_DGBC', 'DGHIPP_DGBCCCK', 'DGHIPP_DGHICAP', 'DGHIPP_DGMOPP', 'DGHIPP_DGTML', ...
        'DGMOPP_DGGC', 'DGMOPP_DGAAC', 'DGMOPP_DGBC', 'DGMOPP_DGBCCCK', 'DGMOPP_DGHICAP', 'DGMOPP_DGMOPP', 'DGMOPP_DGTML', ...
        'DGTML_DGGC', 'DGTML_DGMC', 'DGTML_DGAAC', 'DGTML_DGBC', 'DGTML_DGBCCCK', 'DGTML_DGHICAP', 'DGTML_DGHIPP', 'DGTML_DGMOPP', 'DGTML_DGTML'};

    values = [ ...
        0.069, 0.291, 0.51, 0.4792, 0.1353, 0.4, 0.63, ...
        0.069, 0.291, 0.51, 0.4792, 0.1353, 0.4, 0.63, ...
        4.66, 0.377, 0.67, 0.1824, 0.4328, ...
        0.0245, 0.7045, 0.059, 0.126, 0.015, 0.0826, ...
        1.032, 0.926, 0.5, ...
        1.032, 0.3, 0.8, 0.5, 0.3, ...
        1.032, 0.3, 0.8, 0.5, 0.3, ...
        1.032, 0.3, 0.8, 0.5, 0.3, 0.9, ...
        1.032, 0.245, 0.541, 0.362, 0.226, 0.64, 0.637, ...
        1.032, 0.3, 0.8, 0.5, 0.3, 0.9, 0.9, ...
        1.032, 0.926, 0.245, 0.541, 0.362, 0.226, 0.46, 0.64, 0.637];

    if numel(keys) ~= numel(values)
        error('Internal baseline weight map error: %d keys but %d values.', numel(keys), numel(values));
    end

    wtMap = containers.Map(keys, values);
    baselineWtVec = NaN(1, numel(connNames));

    for ii = 1:numel(connNames)
        key = connNames{ii};
        if ~isKey(wtMap, key)
            error('Missing baseline weight for connection %s. Update get_dg_baseline_weight_vector().', key);
        end
        baselineWtVec(ii) = wtMap(key);
    end

    if any(~isfinite(baselineWtVec)) || any(baselineWtVec <= 0)
        error('Baseline weight vector contains non-finite or non-positive values.');
    end
end

function actualWeights = scale_to_actual_weights(scaleMatrix, baselineWtVec)
    % Converts NM scaling-factor rows into actual synaptic weights.
    % scaleMatrix: nRows x nConnections.
    % baselineWtVec: 1 x nConnections.
    if size(scaleMatrix, 2) ~= numel(baselineWtVec)
        error('scale_to_actual_weights: scaleMatrix has %d columns, but baselineWtVec has %d entries.', ...
            size(scaleMatrix, 2), numel(baselineWtVec));
    end

    actualWeights = bsxfun(@times, scaleMatrix, baselineWtVec);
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

function topIdx = select_top_contrast_by_quadrant(S_beta, S_corr, nPerQuadrant)
    S_beta = S_beta(:);
    S_corr = S_corr(:);

    valid = isfinite(S_beta) & isfinite(S_corr);
    magnitude = hypot(S_beta, S_corr);

    quadrantMasks = { ...
        valid & (S_beta >= 0) & (S_corr >= 0), ...  % high beta / high corr
        valid & (S_beta <  0) & (S_corr >= 0), ...  % low beta / high corr
        valid & (S_beta <  0) & (S_corr <  0), ...  % low beta / low corr
        valid & (S_beta >= 0) & (S_corr <  0)};     % high beta / low corr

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

function plot_contrast_scatter(S_beta, S_corr, connNames, eiTags, isExcSource, labelIdx)
    S_beta = S_beta(:);
    S_corr = S_corr(:);
    isExcSource = isExcSource(:);

    valid = isfinite(S_beta) & isfinite(S_corr);
    if nnz(valid) == 0
        error('No finite beta/correlation contrast scores to plot.');
    end

    labelIdx = labelIdx(:);
    labelIdx = labelIdx(labelIdx >= 1 & labelIdx <= numel(connNames));
    labelIdx = labelIdx(isfinite(S_beta(labelIdx)) & isfinite(S_corr(labelIdx)));

    hold on;

    idxExc = valid & isExcSource;
    idxInh = valid & ~isExcSource;

    scatter(S_beta(idxExc), S_corr(idxExc), 70, ...
        'o', ...
        'filled', ...
        'MarkerFaceColor', [0.75 0.25 0.20], ...
        'MarkerEdgeColor', 'k', ...
        'LineWidth', 0.7, ...
        'DisplayName', 'Excitatory-source');

    scatter(S_beta(idxInh), S_corr(idxInh), 78, ...
        '^', ...
        'filled', ...
        'MarkerFaceColor', [0.20 0.35 0.75], ...
        'MarkerEdgeColor', 'k', ...
        'LineWidth', 0.7, ...
        'DisplayName', 'Inhibitory-source');

    xline(0, 'k-', 'LineWidth', 0.9, 'HandleVisibility', 'off');
    yline(0, 'k-', 'LineWidth', 0.9, 'HandleVisibility', 'off');

    maxAbs = max(abs([S_beta(valid); S_corr(valid)]), [], 'omitnan');
    if isempty(maxAbs) || ~isfinite(maxAbs) || maxAbs <= 0
        maxAbs = 1;
    end
    axisLimit = 1.12 * maxAbs;
    xlim([-axisLimit, axisLimit]);
    ylim([-axisLimit, axisLimit]);
    axis square;

    add_nonoverlap_labels(S_beta, S_corr, connNames, eiTags, labelIdx, axisLimit);

    xlabel('$S_{\beta} = mean(High\ beta) - mean(Low\ beta)$', ...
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

function add_nonoverlap_labels(S_beta, S_corr, connNames, eiTags, labelIdx, axisLimit)
    if isempty(labelIdx)
        return;
    end

    xRange = 2 * axisLimit;
    yRange = 2 * axisLimit;
    dx = 0.025 * xRange;
    dy = 0.012 * yRange;
    minSep = 0.060 * yRange;

    xText = S_beta(labelIdx);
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
    sideGroups = {find(S_beta(labelIdx) >= 0), find(S_beta(labelIdx) < 0)};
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

        if S_beta(idx) >= 0
            hAlign = 'left';
        else
            hAlign = 'right';
        end

        line([S_beta(idx), xText(i)], [S_corr(idx), yText(i)], ...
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
function plot_pca_trajectories(allScales, allIterations, allLosses, baselineWtVec, conditionLabels, rowMode)
    nCond = numel(allScales);

    X = [];
    caseId = [];
    iterId = [];
    lossId = [];

    for k = 1:nCond
        actualWeightsK = scale_to_actual_weights(allScales{k}, baselineWtVec);
        Xk = safe_log2(actualWeightsK);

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
        error('PCA requires at least two non-constant actual-weight dimensions.');
    end

    Xpca = X(:, validCols);

    % MATLAB built-in PCA:
    % Rows = optimization states.
    % Columns = connection-level log2(actual synaptic weight) values.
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

    text(commonStart(1), commonStart(2), '  start: baseline weights, scale = 1', ...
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

function plot_pca_relative_to_mean_wn(allScales, allIterations, allLosses, averagedWeights, baselineWtVec, conditionLabels, rowMode)
    nCond = numel(allScales);

    X = [];
    caseId = [];
    iterId = [];
    lossId = [];

    for k = 1:nCond
        % Key difference from Figure 5:
        % Figure 6 uses log2(actual w^n / mean_4(actual w^n)).
        actualWeightsK = scale_to_actual_weights(allScales{k}, baselineWtVec);
        Xk = safe_log2(bsxfun(@rdivide, actualWeightsK, averagedWeights));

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