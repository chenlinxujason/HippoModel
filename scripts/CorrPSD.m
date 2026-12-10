clear; clc; close all;
initOAT;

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

sz = 5;                          % scatter marker size
title_size = 13;

%% -------------------- Load data --------------------
locsDGGC = 'locs_DGGC.dat';
locsCA3PC = 'locs_CA3PC.dat';

% Three DGGC datasets for Figure 1
datasetFiles = { ...
    '../results/spk_DG_GC_LowCorr_LowTheta.dat', ... //435
    '../results/spk_DG_GC_LowCorr_HighTheta.dat', ...//411
    '../results/spk_DG_GC_HighCorr_HighTheta.dat',...//435
    '../results/spk_DG_GC_HIghCorr_LowTheta.dat'};%411

datasetTitles = { ...
    'Low Corr,Low Theta', ...
    'Low Corr,High Theta', ...
    'High Corr,High Theta', ...
    'High Corr,Low Theta'};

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

%% ------------------------------------------------------------------------
% Use LowCorr_LowTheta as the main dataset for the rest of the script.
% This preserves your original Figure 2-4 logic that uses spkT_DGGC_theta.
% -------------------------------------------------------------------------
spkData_DGGC_theta = D(1).spkData;
Locs_x_DGGC_theta  = D(1).Locs_x;
Locs_y_DGGC_theta  = D(1).Locs_y;
spkY_DGGC_theta    = D(1).spkY;
spkT_DGGC_theta    = D(1).spkT;
spkId_DGGC_theta   = D(1).spkId;

%% -------------------- Pearson correlation coefficient settings --------------------
Nslice   = 20;          % 10 mm -> 20 stripes
ymin     = 0;
ymax     = 10;
edgesY   = linspace(ymin, ymax, Nslice+1);

binMS    = 5;          % BIN_MS (ms)
maxLagMS = 1000;        % MAX_LAG_MS

split_mode = 'random_loc';   % 'sequential' or 'random_loc'
K = 20;
seed = 1;

%% -------------------- PSD settings --------------------
targetBand = [4 8];    % Hz; theta band used here
refBand    = [0.1 60];    % reference band

%% -------------------- Compute Figure 1 metrics for all three datasets --------------------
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

% Shared color axis for all three correlation heatmaps
allAbs = [];
for k = 1:nCond
    allAbs = [allAbs; abs(D(k).CCd(:))];
end
allAbs = allAbs(isfinite(allAbs));
cAbs = prctile(allAbs, 99);
if isempty(cAbs) || ~isfinite(cAbs) || cAbs <= 0
    cAbs = 1e-3;
end
climAbs = [0 cAbs];

%% ==================== FIGURE 1: 4 × 3 comparison ====================
fig1 = figure(1);
set(fig1, 'Position', [30 30 1500 1050], 'Color', 'w');

nR = 4;
nC = nCond;% 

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
    legend(sprintf('\\theta ratio = %.3f', D(k).thetaRatio), 'Location', 'best');
    box on;
end

%% ------------------------------------------------------------------------
% The following code uses LowCorr_LowTheta only.
% This preserves your original downstream logic by using spkT_DGGC_theta.
% -------------------------------------------------------------------------

%% ==================== FIGURE 2: PSD comparison, LowCorr_LowTheta only ====================
%  Left  col – ALL neurons, 10-sec windows
%  Right col – 3 random neurons, full duration, random draws
%  Row 7-8   – summary overlay mean ± std + reference
% =========================================================================

% ---- Determine full recording span ----
fullT0 = min(spkT_DGGC_theta);
fullT1 = max(spkT_DGGC_theta);

% ---- 8 non-overlapping 10-sec segment windows ----
segLen    = 10000;  % ms
nSegs     = 8;

segStarts = (0:nSegs-1) * segLen;
segments  = [segStarts(:), segStarts(:) + segLen];

% ---- Find active non-silent neuron IDs ----
activeIds = unique(spkId_DGGC_theta);
nActive   = numel(activeIds);
fprintf('Total active DGGC neurons: %d\n', nActive);

% ---- Random draws of 3 neurons ----
nNeuronSets = nSegs;
nPick       = 3;
rng(42);
neuronSets  = cell(nNeuronSets, 1);

for k = 1:nNeuronSets
    idx = randperm(nActive, min(nPick, nActive));
    neuronSets{k} = activeIds(idx);
end

% ---- Reference PSD: all neurons, full duration ----
[x_ref, fs_ref]  = build_global_pop_timeseries(spkT_DGGC_theta, spkY_DGGC_theta, edgesY, binMS);
[f_ref, Pxx_ref] = compute_psd_consistent(x_ref, fs_ref);
thetaR_ref = bandpower_ratio(f_ref, Pxx_ref, targetBand, refBand);
slope_ref  = compute_spectral_slope(f_ref, Pxx_ref, [1 4; 14 50]);

% ---- Preallocate ----
nF = numel(f_ref);
PSD_seg     = NaN(nF, nSegs);
PSD_neur    = NaN(nF, nNeuronSets);
thetaR_seg  = NaN(1, nSegs);
thetaR_neur = NaN(1, nNeuronSets);
slope_seg   = NaN(1, nSegs);
slope_neur  = NaN(1, nNeuronSets);

fitRanges = [1 4; 14 50];
legendFS  = 10;

% =====================================================================
% FIGURE 2: semilogx PSD — theta labels only
% =====================================================================
nRows = nSegs + 2;
fig2 = figure(2);
set(fig2, 'Position', [80 10 1100 1350], 'Color', 'w');

% ---- Column headers ----
annotation(fig2, 'textbox', [0.086 0.935 0.38 0.02], ...
    'String', 'All Neurons, 10 sec', ...
    'EdgeColor', 'none', 'HorizontalAlignment', 'center', ...
    'VerticalAlignment', 'middle', 'FontWeight', 'bold', 'FontSize', 14);

annotation(fig2, 'textbox', [0.547 0.935 0.38 0.02], ...
    'String', '3 neurons, full duration', ...
    'EdgeColor', 'none', 'HorizontalAlignment', 'center', ...
    'VerticalAlignment', 'middle', 'FontWeight', 'bold', 'FontSize', 14);

for k = 1:nSegs
    % ============ LEFT COLUMN ============
    [tSeg, ySeg, ~] = restrict_window(spkT_DGGC_theta, spkY_DGGC_theta, spkId_DGGC_theta, ...
                                      segments(k,1), segments(k,2));
    [xSeg, fsSeg]  = build_global_pop_timeseries(tSeg, ySeg, edgesY, binMS);
    [fSeg, PxxSeg] = compute_psd_consistent(xSeg, fsSeg);

    if ~isempty(fSeg) && numel(fSeg) == nF
        PSD_seg(:,k)  = PxxSeg;
        thetaR_seg(k) = bandpower_ratio(fSeg, PxxSeg, targetBand, refBand);
        slope_seg(k)  = compute_spectral_slope(fSeg, PxxSeg, fitRanges);
    end

    subplot(nRows, 2, 2*(k-1)+1);
    hSeg = semilogx(fSeg, PxxSeg, 'k', 'LineWidth', 1);
    hold on;
    xline(targetBand(1), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
    xline(targetBand(2), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
    xlim([0.5 50]);
    box on;

    legend(hSeg, sprintf('t = [%g-%g] s', segments(k,1)/1000, segments(k,2)/1000), ...
           'Location', 'best', 'FontSize', legendFS);

    text(0.98, 0.92, sprintf('\\theta = %.3f', thetaR_seg(k)), ...
         'Units', 'normalized', 'HorizontalAlignment', 'right', ...
         'FontSize', 10, 'BackgroundColor', 'w');

    if k == 4
        ylabel('Normalized PSD', 'FontSize', 14, 'FontWeight', 'bold');
    end

    % ============ RIGHT COLUMN ============
    mask_n = ismember(spkId_DGGC_theta, neuronSets{k});
    [xNeur, fsNeur] = build_global_pop_timeseries( ...
        spkT_DGGC_theta(mask_n), spkY_DGGC_theta(mask_n), edgesY, binMS);

    [fNeur, PxxNeur] = compute_psd_consistent(xNeur, fsNeur);

    if ~isempty(fNeur) && numel(fNeur) == nF
        PSD_neur(:,k)  = PxxNeur;
        thetaR_neur(k) = bandpower_ratio(fNeur, PxxNeur, targetBand, refBand);
        slope_neur(k)  = compute_spectral_slope(fNeur, PxxNeur, fitRanges);
    end

    subplot(nRows, 2, 2*(k-1)+2);
    hNeur = semilogx(fNeur, PxxNeur, 'k', 'LineWidth', 1);
    hold on;
    xline(targetBand(1), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
    xline(targetBand(2), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
    xlim([0.5 50]);
    box on;

    legend(hNeur, sprintf('IDs: %s', mat2str(neuronSets{k})), ...
           'Location', 'best', 'FontSize', legendFS);

    text(0.98, 0.92, sprintf('\\theta = %.3f', thetaR_neur(k)), ...
         'Units', 'normalized', 'HorizontalAlignment', 'right', ...
         'FontSize', 10, 'BackgroundColor', 'w');
end

% ============ Summary rows ============

% -- Left summary --
subplot(nRows, 2, [2*nSegs+1, 2*nSegs+3]);
mu_seg = mean(PSD_seg, 2, 'omitnan');
sd_seg = std(PSD_seg, 0, 2, 'omitnan');
fill_between_log(f_ref, mu_seg, sd_seg, [0.75 0.85 1.0]);
hold on;

h1 = semilogx(f_ref, mu_seg, 'b', 'LineWidth', 1.5);
h2 = semilogx(f_ref, Pxx_ref, 'r--', 'LineWidth', 1.0);

xline(targetBand(1), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
xline(targetBand(2), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
xlim([0.5 50]);
box on;
set(gca, 'XScale', 'log');
title('Summary: All neurons, 10s segments', 'FontSize', 10);
xlabel('Frequency (Hz)');
legend([h1, h2], ...
       sprintf('mean \\pm 1 std; \\theta = %.3f \\pm %.3f', ...
               mean(thetaR_seg, 'omitnan'), std(thetaR_seg, 'omitnan')), ...
       sprintf('ref(all, full): \\theta = %.3f', thetaR_ref), ...
       'Location', 'best', 'FontSize', legendFS);

% -- Right summary --
subplot(nRows, 2, [2*nSegs+2, 2*nSegs+4]);
mu_neur = mean(PSD_neur, 2, 'omitnan');
sd_neur = std(PSD_neur, 0, 2, 'omitnan');
fill_between_log(f_ref, mu_neur, sd_neur, [1.0 0.85 0.75]);
hold on;

h3 = semilogx(f_ref, mu_neur, 'b', 'LineWidth', 1.5);
h4 = semilogx(f_ref, Pxx_ref, 'r--', 'LineWidth', 1.0);

xline(targetBand(1), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
xline(targetBand(2), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
xlim([0.5 50]);
box on;
set(gca, 'XScale', 'log');
title('Summary: 3 neurons, full duration', 'FontSize', 10);
xlabel('Frequency (Hz)');
legend([h3, h4], ...
       sprintf('mean \\pm 1 std; \\theta = %.3f \\pm %.3f', ...
               mean(thetaR_neur, 'omitnan'), std(thetaR_neur, 'omitnan')), ...
       sprintf('ref(all, full): \\theta = %.3f', thetaR_ref), ...
       'Location', 'best', 'FontSize', legendFS);

%% =====================================================================
% FIGURE 3: log-log PSD — beta spectral slope labels only
% =====================================================================
fig3 = figure(3);
set(fig3, 'Position', [180 10 1100 1350], 'Color', 'w');

% ---- Column headers ----
annotation(fig3, 'textbox', [0.086 0.935 0.38 0.02], ...
    'String', 'All Neurons, 10 sec', ...
    'EdgeColor', 'none', 'HorizontalAlignment', 'center', ...
    'VerticalAlignment', 'middle', 'FontWeight', 'bold', 'FontSize', 14);

annotation(fig3, 'textbox', [0.547 0.935 0.38 0.02], ...
    'String', '3 neurons, full duration', ...
    'EdgeColor', 'none', 'HorizontalAlignment', 'center', ...
    'VerticalAlignment', 'middle', 'FontWeight', 'bold', 'FontSize', 14);

for k = 1:nSegs
    % ============ LEFT COLUMN ============
    fSeg_k   = f_ref;
    PxxSeg_k = PSD_seg(:,k);

    subplot(nRows, 2, 2*(k-1)+1);
    plot(log10(fSeg_k), log10(PxxSeg_k), 'k', 'LineWidth', 1);
    hold on;
    xline(log10(targetBand(1)), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
    xline(log10(targetBand(2)), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
    xlim(log10([0.5 50]));
    box on;

    legend(sprintf('t = [%g-%g] s', segments(k,1)/1000, segments(k,2)/1000), ...
           'Location', 'best', 'FontSize', legendFS);

    text(0.98, 0.92, sprintf('\\beta = %.2f', slope_seg(k)), ...
         'Units', 'normalized', 'HorizontalAlignment', 'right', ...
         'FontSize', 10, 'BackgroundColor', 'w');

    if k == 4
        ylabel('log_{10}(Normalized PSD)', 'FontSize', 14, 'FontWeight', 'bold');
    end

    if k == nSegs
        xlabel('log_{10}(Frequency)');
    end

    % ============ RIGHT COLUMN ============
    PxxNeur_k = PSD_neur(:,k);

    subplot(nRows, 2, 2*(k-1)+2);
    plot(log10(f_ref), log10(PxxNeur_k), 'k', 'LineWidth', 1);
    hold on;
    xline(log10(targetBand(1)), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
    xline(log10(targetBand(2)), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
    xlim(log10([0.5 50]));
    box on;

    legend(sprintf('IDs: %s', mat2str(neuronSets{k})), ...
           'Location', 'best', 'FontSize', legendFS);

    text(0.98, 0.92, sprintf('\\beta = %.2f', slope_neur(k)), ...
         'Units', 'normalized', 'HorizontalAlignment', 'right', ...
         'FontSize', 10, 'BackgroundColor', 'w');

    if k == nSegs
        xlabel('log_{10}(Frequency)');
    end
end

% ============ Summary rows ============

% -- Left summary --
subplot(nRows, 2, [2*nSegs+1, 2*nSegs+3]);
logmu_seg = mean(log10(PSD_seg), 2, 'omitnan');
logsd_seg = std(log10(PSD_seg), 0, 2, 'omitnan');
fill_between_lin(log10(f_ref), logmu_seg, logsd_seg, [0.75 0.85 1.0]);
hold on;

h1 = plot(log10(f_ref), logmu_seg, 'b', 'LineWidth', 1.5);
h2 = plot(log10(f_ref), log10(Pxx_ref), 'r--', 'LineWidth', 1.0);

xline(log10(targetBand(1)), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
xline(log10(targetBand(2)), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
xlim(log10([0.5 50]));
box on;
title('Summary: All neurons, 10s segments', 'FontSize', 10);
xlabel('log_{10}(Frequency)');
legend([h1, h2], ...
       sprintf('mean \\pm 1 std; \\beta = %.2f \\pm %.2f', ...
               mean(slope_seg, 'omitnan'), std(slope_seg, 'omitnan')), ...
       sprintf('ref(all, full): \\beta = %.2f', slope_ref), ...
       'Location', 'best', 'FontSize', legendFS);

% -- Right summary --
subplot(nRows, 2, [2*nSegs+2, 2*nSegs+4]);
logmu_neur = mean(log10(PSD_neur), 2, 'omitnan');
logsd_neur = std(log10(PSD_neur), 0, 2, 'omitnan');
fill_between_lin(log10(f_ref), logmu_neur, logsd_neur, [1.0 0.85 0.75]);
hold on;

h3 = plot(log10(f_ref), logmu_neur, 'b', 'LineWidth', 1.5);
h4 = plot(log10(f_ref), log10(Pxx_ref), 'r--', 'LineWidth', 1.0);

xline(log10(targetBand(1)), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
xline(log10(targetBand(2)), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
xlim(log10([0.5 50]));
box on;
title('Summary: 3 neurons, full duration', 'FontSize', 10);
xlabel('log_{10}(Frequency)');
legend([h3, h4], ...
       sprintf('mean \\pm 1 std; \\beta = %.2f \\pm %.2f', ...
               mean(slope_neur, 'omitnan'), std(slope_neur, 'omitnan')), ...
       sprintf('ref(all, full): \\beta = %.2f', slope_ref), ...
       'Location', 'best', 'FontSize', legendFS);

% ---- Console summary ----
fprintf('\n===== PSD Comparison Summary: LowCorr_LowTheta =====\n');
fprintf('Reference all neurons, full duration: theta = %.4f, slope = %.3f\n', thetaR_ref, slope_ref);

fprintf('\n--- All neurons, 10s segments ---\n');
for k = 1:nSegs
    fprintf('  Seg %d [%5.0f-%5.0f ms]: theta = %.4f, slope = %.3f\n', ...
            k, segments(k,1), segments(k,2), thetaR_seg(k), slope_seg(k));
end
fprintf('  Mean +/- std: theta = %.4f +/- %.4f, slope = %.3f +/- %.3f\n', ...
        mean(thetaR_seg, 'omitnan'), std(thetaR_seg, 'omitnan'), ...
        mean(slope_seg, 'omitnan'),  std(slope_seg, 'omitnan'));

fprintf('\n--- 3 neurons, full duration ---\n');
for k = 1:nNeuronSets
    fprintf('  Draw %d IDs %s: theta = %.4f, slope = %.3f\n', ...
            k, mat2str(neuronSets{k}), thetaR_neur(k), slope_neur(k));
end
fprintf('  Mean +/- std: theta = %.4f +/- %.4f, slope = %.3f +/- %.3f\n', ...
        mean(thetaR_neur, 'omitnan'), std(thetaR_neur, 'omitnan'), ...
        mean(slope_neur, 'omitnan'),  std(slope_neur, 'omitnan'));
fprintf('=====================================================\n');

%% ==================== FIGURE 4: Sim3 comparison ====================
% DGGC only, same window as Figure 1.
% Left  = same PSD as Figure 1 first-column restricted DGGC window.
% Right = sum over neurons of PSD(each neuron's binned spike train), same window.

sim3_low = low;
sim3_up  = up;

% -------- Left: use same PSD as Figure 1 LowCorr_LowTheta --------
f_sum_then_psd   = D(1).fPSD;
Pxx_sum_then_psd = D(1).Pxx;

% -------- Right: same restricted DGGC window --------
tSim3  = D(1).spkT_win;
idSim3 = D(1).spkId_win;

% Use the same bin-grid style as Figure 1 population trace
t0_sim3     = min(tSim3);
tEdges_sim3 = t0_sim3 : binMS : (max(tSim3) + binMS);
nBins       = numel(tEdges_sim3) - 1;
fs_sim3     = D(1).fs;

binIdx = discretize(tSim3, tEdges_sim3);
valid  = ~isnan(binIdx);

[idList, ~, rowIdx] = unique(idSim3(valid));
nUsed_sim3 = numel(idList);

% neuron x time-bin sparse matrix
S = sparse(rowIdx, binIdx(valid), 1, nUsed_sim3, nBins);

% Welch settings
nperseg  = min(256, nBins);
noverlap = floor(nperseg / 2);
nfft     = 1024;

% Sum raw neuron PSDs in batches
Pxx_psd_then_sum_raw = zeros(nfft/2 + 1, 1);
batchSize = 500;

for b = 1:batchSize:nUsed_sim3
    cols = b:min(b + batchSize - 1, nUsed_sim3);

    % timeBins x neuronsInBatch
    Xb = full(S(cols, :)).';
    Xb = Xb - mean(Xb, 1);

    [Pxx_b, f_b] = pwelch(Xb, hann(nperseg), noverlap, nfft, fs_sim3);
    Pxx_psd_then_sum_raw = Pxx_psd_then_sum_raw + sum(Pxx_b, 2);
end

% Match Figure 1 display convention:
% if left PSD is already unit-area normalized, normalize right once at the end.
left_area = trapz(f_sum_then_psd, Pxx_sum_then_psd);

if isfinite(left_area) && abs(left_area - 1) < 0.05
    right_area = trapz(f_b, Pxx_psd_then_sum_raw);
    if isfinite(right_area) && right_area > 0
        Pxx_psd_then_sum = Pxx_psd_then_sum_raw / right_area;
    else
        Pxx_psd_then_sum = NaN(size(Pxx_psd_then_sum_raw));
    end
    ylab_txt = 'Normalized PSD';
else
    Pxx_psd_then_sum = Pxx_psd_then_sum_raw;
    ylab_txt = 'PSD(unit^2/Hz)';
end

fprintf('\n===== Figure 4 area check =====\n');
fprintf('Left  area = %.8f\n', trapz(f_sum_then_psd, Pxx_sum_then_psd));
fprintf('Right area = %.8f\n', trapz(f_b, Pxx_psd_then_sum));
fprintf('Neurons included = %d\n', nUsed_sim3);
fprintf('===============================\n');

fig4 = figure(4);
set(fig4, 'Position', [150 200 1100 420], 'Color', 'w');

subplot(2,1,1);
semilogx(f_sum_then_psd, Pxx_sum_then_psd, 'k', 'LineWidth', 1.5);
hold on;
xline(targetBand(1), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
xline(targetBand(2), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
xlim([0.5 50]);
box on;
ylabel(ylab_txt);
title('DGGC: sum spikes \rightarrow PSD', 'FontSize', 12);

subplot(2,1,2);
semilogx(f_b, Pxx_psd_then_sum, 'k', 'LineWidth', 1.5);
hold on;
xline(targetBand(1), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
xline(targetBand(2), '--', 'Color', [0.8 0.2 0.2], 'LineWidth', 0.5);
xlim([0.5 50]);
box on;
xlabel('Frequency (Hz)');
ylabel(ylab_txt);
title('DGGC: sum neuron PSDs', 'FontSize', 12);

%% ==================== Helper functions ==================================

function beta = compute_spectral_slope(f, Pxx, fitRanges)
    if isempty(f) || isempty(Pxx)
        beta = NaN;
        return;
    end

    mask = false(size(f));
    for i = 1:size(fitRanges, 1)
        mask = mask | (f >= fitRanges(i,1) & f <= fitRanges(i,2));
    end

    f_fit = f(mask);
    P_fit = Pxx(mask);

    valid = (f_fit > 0) & (P_fit > 0) & isfinite(P_fit);
    f_fit = f_fit(valid);
    P_fit = P_fit(valid);

    if numel(f_fit) < 3
        beta = NaN;
        return;
    end

    p = polyfit(log10(f_fit), log10(P_fit), 1);
    beta = -p(1);
end

function fill_between_log(f, mu, sd, col)
    upper = mu + sd;
    lower = max(mu - sd, 0);

    fv = [f(:); flipud(f(:))];
    yv = [upper(:); flipud(lower(:))];

    good = isfinite(fv) & isfinite(yv);
    fill(fv(good), yv(good), col, 'EdgeColor', 'none', 'FaceAlpha', 0.45);
    set(gca, 'XScale', 'log');
end

function fill_between_lin(fx, mu, sd, col)
    upper = mu + sd;
    lower = mu - sd;

    fv = [fx(:); flipud(fx(:))];
    yv = [upper(:); flipud(lower(:))];

    good = isfinite(fv) & isfinite(yv);
    fill(fv(good), yv(good), col, 'EdgeColor', 'none', 'FaceAlpha', 0.45);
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
