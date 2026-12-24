
clear
clc
clear
close all
initOAT;

%% Define necessary variables for generationg plot and histogram
alp = 0.35;
low = 10000;up = 13000;% 3 sec low = 10000;up = 13000;
sz = 1;

tickStep = 1000;  % 1 seconds in ms
myTicks = low : tickStep : up;
myTickLabels_s = myTicks / 1000;% in second

num_bins = 20;% for histogram
title_size = 18;
num_ticks = 6; % You can change this to increase/decrease the number of ticks
tick_positions = linspace(low, up, num_ticks);
tick_labels = arrayfun(@num2str, linspace(low/1000, up/1000, num_ticks), 'UniformOutput', false);


%% read neuron index location
% User need to include 'locs_.dat' within '.../scripts'
locsMEC3 = 'locs_MEC3.dat'; locsLEC3 = 'locs_LEC3.dat';
locsCA3PC = 'locs_CA3PC.dat';
locsCA1PC = 'locs_CA1PC.dat';locsCA1BC = 'locs_CA1BC.dat';
locsCA1AAC = 'locs_CA1AAC.dat';locsCA1BCCCK = 'locs_CA1BCCCK.dat';
locsCA1BisC = 'locs_CA1BisC.dat';locsCA1OLM = 'locs_CA1OLM.dat';
locsCA1TL = 'locs_CA1TL.dat';locsCA1NG = 'locs_CA1NG.dat';


%% Read spike
SR_MEC3 = SpikeReader('../results/spk_EC_MEC3.dat');
spkData_MEC3 = SR_MEC3.readSpikes(-1);

SR_LEC3 = SpikeReader('../results/spk_EC_LEC3.dat');
spkData_LEC3 = SR_LEC3.readSpikes(-1);

SR_CA3PC = SpikeReader('../results/spk_CA3_PC.dat');
spkData_CA3PC = SR_CA3PC.readSpikes(-1);

SR_CA1PC = SpikeReader('../results/spk_CA1_PC.dat');
%SR_CA1PC = SpikeReader('../results/spk_CA1_PC(2Hz).dat');
spkData_CA1PC = SR_CA1PC.readSpikes(-1);

SR_CA1BC = SpikeReader('../results/spk_CA1_BC.dat');
spkData_CA1BC = SR_CA1BC.readSpikes(-1);

SR_CA1BCCCK = SpikeReader('../results/spk_CA1_BCCCK.dat');
spkData_CA1BCCCK = SR_CA1BCCCK.readSpikes(-1);

SR_CA1BisC = SpikeReader('../results/spk_CA1_BisC.dat');
spkData_CA1BisC = SR_CA1BisC.readSpikes(-1);

SR_CA1AAC = SpikeReader('../results/spk_CA1_AAC.dat');
spkData_CA1AAC = SR_CA1AAC.readSpikes(-1);

SR_CA1OLM = SpikeReader('../results/spk_CA1_OLM.dat');
spkData_CA1OLM = SR_CA1OLM.readSpikes(-1);

SR_CA1TL = SpikeReader('../results/spk_CA1_TL.dat');
spkData_CA1TL = SR_CA1TL.readSpikes(-1);

SR_CA1NG = SpikeReader('../results/spk_CA1_NG.dat');
spkData_CA1NG = SR_CA1NG.readSpikes(-1);

% nR_CA1PC = NeuronReader('../results/n_CA1_PC.dat');
% Values_CA1PC = nR_CA1PC.readValues;
% voltage_CA1PC = Values_CA1PC.v;
% current_CA1PC = Values_CA1PC.I;
% recovery_CA1PC = Values_CA1PC.u;


%% Access spike trains based on anatomical locations
[locs_x_MEC3,locs_y_MEC3,spkMEC3_x,spkMEC3_y,spkTimes_MEC3] = ...
    AccessLocationData(locsMEC3,spkData_MEC3);
[locs_x_LEC3,locs_y_LEC3,spkLEC3_x,spkLEC3_y,spkTimes_LEC3] = ...
    AccessLocationData(locsLEC3,spkData_LEC3);

[locs_x_CA3PC,locs_y_CA3PC,spkCA3PC_x,spkCA3PC_y,spkTimes_CA3PC] = ...
    AccessLocationData(locsCA3PC,spkData_CA3PC);

[locs_x_CA1PC,locs_y_CA1PC,spkCA1PC_x,spkCA1PC_y,spkTimes_CA1PC] = ...
    AccessLocationData(locsCA1PC,spkData_CA1PC);
[locs_x_CA1BisC,locs_y_CA1BisC,spkCA1BisC_x,spkCA1BisC_y,spkTimes_CA1BisC] = ...
    AccessLocationData(locsCA1BisC,spkData_CA1BisC);

[locs_x_CA1BC,locs_y_CA1BC,spkCA1BC_x,spkCA1BC_y,spkTimes_CA1BC] = ...
    AccessLocationData(locsCA1BC,spkData_CA1BC);

[locs_x_CA1BCCCK,locs_y_CA1BCCCK,spkCA1BCCCK_x,spkCA1BCCCK_y,spkTimes_CA1BCCCK] = ...
    AccessLocationData(locsCA1BCCCK,spkData_CA1BCCCK);


[locs_x_CA1AAC,locs_y_CA1AAC,spkCA1AAC_x,spkCA1AAC_y,spkTimes_CA1AAC] = ...
   AccessLocationData(locsCA1AAC,spkData_CA1AAC);
[locs_x_CA1OLM,locs_y_CA1OLM,spkCA1OLM_x,spkCA1OLM_y,spkTimes_CA1OLM] = ...
    AccessLocationData(locsCA1OLM,spkData_CA1OLM);
[locs_x_CA1TL,locs_y_CA1TL,spkCA1TL_x,spkCA1TL_y,spkTimes_CA1TL] = ...
    AccessLocationData(locsCA1TL,spkData_CA1TL);
[locs_x_CA1NG,locs_y_CA1NG,spkCA1NG_x,spkCA1NG_y,spkTimes_CA1NG] = ...
    AccessLocationData(locsCA1NG,spkData_CA1NG);


%% only for CA1PC,reverse indice since spkData has reverse mapping to locs

% Define anatomical location thresholds
ventral_threshold = 3.33;dorsal_threshold = 6.67;

numNeurons = length(locs_y_CA1PC);  % Total number of neurons
totalNeurons = max(spkData_CA1PC(2,:)); % This should match numNeurons

% Mapping neuron indices from spkData_CA1PC to the reversed order in locs_y_CA1PC
reversedIndices = numNeurons - spkData_CA1PC(2,:) + 1;
reversedLocs_y_CA1PC = locs_y_CA1PC(end:-1:1); 

% Now find the indices of neurons in each category based on reversedLocs_y_CA1PC
ventralIndicesReversed = find(reversedLocs_y_CA1PC < 3.33);  % Use reversedLocs_y_CA1PC for correct mapping
intermediateIndicesReversed = find(reversedLocs_y_CA1PC > 3.33 & reversedLocs_y_CA1PC < 6.67);
dorsalIndicesReversed = find(reversedLocs_y_CA1PC >= 6.67);

% Mapping back to original indices for ventral, intermediate, and dorsal
interIndices = numNeurons - intermediateIndicesReversed + 1;
dorsalIndices = numNeurons - dorsalIndicesReversed + 1;

% ventralIndices = numNeurons - ventralIndicesReversed + 1;
ventralOriginalIndices = numNeurons - ventralIndicesReversed + 1;
ventralIndices = ventralOriginalIndices(ventralOriginalIndices <= totalNeurons);

%% CA1 PC weight (only for plot!)
y=0:10;
we = 0.57-0.028*0.57*y;% simulation k=-2.8
wi = 0.11+0.012*0.11*y;% simulation k=1.2

fig1= figure(1);
subplot(3,1,1)
scatter(spkTimes_MEC3,spkMEC3_y,sz,'k','filled');ylabel('Dorso-Ventral(mm)','FontSize',12);
alpha(0.5);xlim([low,up]);title('MECIII PC');

subplot(3,1,2)
scatter(spkTimes_CA1PC,spkCA1PC_y,sz,'k','filled');ylabel('Dorso-Ventral(mm)','FontSize',12);
alpha(0.5);xlim([low,up]);
title('CA1 PC');

subplot(3,1,3)
scatter(spkTimes_CA1BC,spkCA1BC_y, sz,'k','filled');ylabel('Dorso-Ventral(mm)','FontSize',12);
alpha(0.4);xlim([low,up]);title('CA1 BC');



%% ======================================================================
%  FIGURE 7 - CA1 raster plot only
% ======================================================================

ca1Names = {'PC','AAC','BC','BCCCK','BisC','OLM','TL','NG'};

ca1SpikeTimes = {spkTimes_CA1PC, spkTimes_CA1AAC, spkTimes_CA1BC, ...
                 spkTimes_CA1BCCCK, spkTimes_CA1BisC, spkTimes_CA1OLM, ...
                 spkTimes_CA1TL, spkTimes_CA1NG};

ca1SpikeY = {spkCA1PC_y, spkCA1AAC_y, spkCA1BC_y, ...
             spkCA1BCCCK_y, spkCA1BisC_y, spkCA1OLM_y, ...
             spkCA1TL_y, spkCA1NG_y};

ca1RasterAlpha = [0.35, 0.3, 0.08, 0.4, 0.50, 0.10, 0.90, 0.45];% CA1 alpha=0.25, can increase to 0.35

% PC occupies four rows; all other CA1 neuron types occupy one row
ca1RasterRows = {[1 2 3 4], 5, 6, 7, 8, 9, 10, 11};

figure(7); clf;
set(gcf, 'Units', 'normalized', 'Position', [0.12, 0.05, 0.55, 0.88]);

for k = 1:numel(ca1Names)
    subplot(11, 1, ca1RasterRows{k});

    scatter(ca1SpikeTimes{k}, ca1SpikeY{k}, sz, 'k', 'filled');
    alpha(ca1RasterAlpha(k));

    xlim([low up]);
    ylim([0 10]);

    ax = gca;
    ax.Box = 'off';
    ax.FontSize = 12;   % x/y tick number size

    yl = ylabel(ca1Names{k});
    yl.FontSize = 14;   % neuron-type label size
    yl.FontWeight = 'normal';
    yl.Color = 'k';

    if k < numel(ca1Names)
        ax.XTick = [];
    else
        xticks(tick_positions);
        xticklabels(tick_labels);
        xlabel('Time (sec)', 'FontSize', 17);
    end
end



%% Calculate firing rate and ISI in 3 sec windows, same as raster plot length
% CA1PCFiringRates    = calculateFiringRates(spkData_CA1PC,    low, up);
% CA1PCISIs           = calculateISIs(spkData_CA1PC,           low, up);
% 
% CA1BCFiringRates    = calculateFiringRates(spkData_CA1BC,    low, up);
% CA1BCISIs           = calculateISIs(spkData_CA1BC,           low, up);
% 
% CA1AACFiringRates   = calculateFiringRates(spkData_CA1AAC,   low, up);
% CA1AACISIs          = calculateISIs(spkData_CA1AAC,          low, up);
% 
% CA1BCCCKFiringRates = calculateFiringRates(spkData_CA1BCCCK, low, up);
% CA1BCCCKISIs        = calculateISIs(spkData_CA1BCCCK,        low, up);
% 
% CA1BisCFiringRates  = calculateFiringRates(spkData_CA1BisC,  low, up);
% CA1BisCISIs         = calculateISIs(spkData_CA1BisC,         low, up);
% 
% CA1OLMFiringRates   = calculateFiringRates(spkData_CA1OLM,   low, up);
% CA1OLMISIs          = calculateISIs(spkData_CA1OLM,          low, up);
% 
% CA1TLFiringRates    = calculateFiringRates(spkData_CA1TL,    low, up);
% CA1TLISIs           = calculateISIs(spkData_CA1TL,           low, up);
% 
% CA1NGFiringRates    = calculateFiringRates(spkData_CA1NG,    low, up);
% CA1NGISIs           = calculateISIs(spkData_CA1NG,           low, up);



%% Calculate firing rate and ISI in 10 sec windows
frlow = 10000;
frhigh  = 20000;   % 10 s window

% CA1PCFiringRates    = calculateFiringRates(spkData_CA1PC,    frlow, frhigh);
% CA1PCISIs           = calculateISIs(spkData_CA1PC,           frlow, frhigh);

CA1PCFiringRates    = calculateFiringRates(spkData_CA1PC,    frlow, frhigh);
% CA1PCISIs           = calculateISIs(spkData_CA1PC,           7000, 35000);


CA1BCFiringRates    = calculateFiringRates(spkData_CA1BC,    frlow, frhigh);
% CA1BCISIs           = calculateISIs(spkData_CA1BC,           frlow, frhigh);

CA1AACFiringRates   = calculateFiringRates(spkData_CA1AAC,   frlow, frhigh);
% CA1AACISIs          = calculateISIs(spkData_CA1AAC,          frlow, frhigh);

CA1BCCCKFiringRates = calculateFiringRates(spkData_CA1BCCCK, frlow, frhigh);
% CA1BCCCKISIs        = calculateISIs(spkData_CA1BCCCK,        frlow, frhigh);

CA1BisCFiringRates  = calculateFiringRates(spkData_CA1BisC,  frlow, frhigh);
% CA1BisCISIs         = calculateISIs(spkData_CA1BisC,         frlow, frhigh);

CA1OLMFiringRates   = calculateFiringRates(spkData_CA1OLM,   frlow, frhigh);
% CA1OLMISIs          = calculateISIs(spkData_CA1OLM,          frlow, frhigh);

CA1TLFiringRates    = calculateFiringRates(spkData_CA1TL,    frlow, frhigh);
% CA1TLISIs           = calculateISIs(spkData_CA1TL,           frlow, frhigh);

CA1NGFiringRates    = calculateFiringRates(spkData_CA1NG,    frlow, frhigh);
% CA1NGISIs           = calculateISIs(spkData_CA1NG,           frlow, frhigh);


%% Calculate cross correlation and PSD
binMS = 5; % 5ms, match with C++

% ---------------- Cross-correlation settings ----------------
sres   = 0.05;     % mm
twidth = 1500;     % ms (half-width)
ymin = 0; 
ymax = 10;
maxDist = ymax;    % mm (match your earlier usage)
ratio = 20;  % Do downsample only for calculating CC

% ---------------- 1) Compute CC maps ----------------
[CC_CA1PC,    distAxis, lagAxis] = autocorr2d_pairwise(spkTimes_CA1PC,    spkCA1PC_y,    low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_CA1BC,    ~,        ~      ] = autocorr2d_pairwise(spkTimes_CA1BC,    spkCA1BC_y,    low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_CA1AAC,   ~,        ~      ] = autocorr2d_pairwise(spkTimes_CA1AAC,   spkCA1AAC_y,   low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_CA1BCCCK, ~,        ~      ] = autocorr2d_pairwise(spkTimes_CA1BCCCK, spkCA1BCCCK_y, low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_CA1BisC,  ~,        ~      ] = autocorr2d_pairwise(spkTimes_CA1BisC,  spkCA1BisC_y,  low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_CA1OLM,   ~,        ~      ] = autocorr2d_pairwise(spkTimes_CA1OLM,   spkCA1OLM_y,   low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_CA1TL,    ~,        ~      ] = autocorr2d_pairwise(spkTimes_CA1TL,    spkCA1TL_y,    low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_CA1NG,    ~,        ~      ] = autocorr2d_pairwise(spkTimes_CA1NG,    spkCA1NG_y,    low, up, binMS, sres, ymin, ymax, maxDist, twidth);

% Shared clim for abs(CC) heatmaps (robust)
allAbs = [abs(CC_CA1PC(:)); abs(CC_CA1BC(:)); abs(CC_CA1AAC(:)); abs(CC_CA1BCCCK(:)); ...
          abs(CC_CA1BisC(:)); abs(CC_CA1OLM(:)); abs(CC_CA1TL(:)); abs(CC_CA1NG(:))];
allAbs = allAbs(isfinite(allAbs));
cAbs = prctile(allAbs, 99);
if isempty(cAbs) || ~isfinite(cAbs) || cAbs <= 0, cAbs = 1e-3; end
climAbs = [0 cAbs];


%% ---- define histogram bins per neuron (easy to adjust) ----
num_bins_CA1PC     = 20;  num_bins_CA1PC_ISI     = 20;
num_bins_CA1BC     = 20;  num_bins_CA1BC_ISI     = 20;
num_bins_CA1AAC    = 20;  num_bins_CA1AAC_ISI    = 20;
num_bins_CA1BCCCK  = 20;  num_bins_CA1BCCCK_ISI  = 20;
num_bins_CA1BisC   = 20;  num_bins_CA1BisC_ISI   = 20;
num_bins_CA1OLM    = 20;  num_bins_CA1OLM_ISI    = 20;
num_bins_CA1TL     = 20;  num_bins_CA1TL_ISI     = 20;
num_bins_CA1NG     = 20;  num_bins_CA1NG_ISI     = 20;



%% ---- PSD settings ----
Nslice_psd = 200;
edgesY_psd = linspace(ymin, ymax, Nslice_psd+1);

% ---- Compute PSD for each CA1 neuron type using 10 s window [frlow, frhigh] ----

% CA1PC
mask_pc = (spkTimes_CA1PC >= frlow) & (spkTimes_CA1PC <= frhigh);
[x_psd_PC, fs_psd_PC] = build_global_pop_timeseries( ...
    spkTimes_CA1PC(mask_pc), spkCA1PC_y(mask_pc), edgesY_psd, binMS);
[f_psd_PC, Pxx_psd_PC] = compute_psd(x_psd_PC, fs_psd_PC);

% CA1BC
mask_bc = (spkTimes_CA1BC >= frlow) & (spkTimes_CA1BC <= frhigh);
[x_psd_BC, fs_psd_BC] = build_global_pop_timeseries( ...
    spkTimes_CA1BC(mask_bc), spkCA1BC_y(mask_bc), edgesY_psd, binMS);
[f_psd_BC, Pxx_psd_BC] = compute_psd(x_psd_BC, fs_psd_BC);

% CA1AAC
mask_aac = (spkTimes_CA1AAC >= frlow) & (spkTimes_CA1AAC <= frhigh);
[x_psd_AAC, fs_psd_AAC] = build_global_pop_timeseries( ...
    spkTimes_CA1AAC(mask_aac), spkCA1AAC_y(mask_aac), edgesY_psd, binMS);
[f_psd_AAC, Pxx_psd_AAC] = compute_psd(x_psd_AAC, fs_psd_AAC);

% CA1BCCCK
mask_bccck = (spkTimes_CA1BCCCK >= frlow) & (spkTimes_CA1BCCCK <= frhigh);
[x_psd_BCCCK, fs_psd_BCCCK] = build_global_pop_timeseries( ...
    spkTimes_CA1BCCCK(mask_bccck), spkCA1BCCCK_y(mask_bccck), edgesY_psd, binMS);
[f_psd_BCCCK, Pxx_psd_BCCCK] = compute_psd(x_psd_BCCCK, fs_psd_BCCCK);

% CA1BisC
mask_bisc = (spkTimes_CA1BisC >= frlow) & (spkTimes_CA1BisC <= frhigh);
[x_psd_BisC, fs_psd_BisC] = build_global_pop_timeseries( ...
    spkTimes_CA1BisC(mask_bisc), spkCA1BisC_y(mask_bisc), edgesY_psd, binMS);
[f_psd_BisC, Pxx_psd_BisC] = compute_psd(x_psd_BisC, fs_psd_BisC);

% CA1OLM
mask_olm = (spkTimes_CA1OLM >= frlow) & (spkTimes_CA1OLM <= frhigh);
[x_psd_OLM, fs_psd_OLM] = build_global_pop_timeseries( ...
    spkTimes_CA1OLM(mask_olm), spkCA1OLM_y(mask_olm), edgesY_psd, binMS);
[f_psd_OLM, Pxx_psd_OLM] = compute_psd(x_psd_OLM, fs_psd_OLM);

% CA1TL
mask_tl = (spkTimes_CA1TL >= frlow) & (spkTimes_CA1TL <= frhigh);
[x_psd_TL, fs_psd_TL] = build_global_pop_timeseries( ...
    spkTimes_CA1TL(mask_tl), spkCA1TL_y(mask_tl), edgesY_psd, binMS);
[f_psd_TL, Pxx_psd_TL] = compute_psd(x_psd_TL, fs_psd_TL);

% CA1NG
mask_ng = (spkTimes_CA1NG >= frlow) & (spkTimes_CA1NG <= frhigh);
[x_psd_NG, fs_psd_NG] = build_global_pop_timeseries( ...
    spkTimes_CA1NG(mask_ng), spkCA1NG_y(mask_ng), edgesY_psd, binMS);
[f_psd_NG, Pxx_psd_NG] = compute_psd(x_psd_NG, fs_psd_NG);



%% ======================================================================
%  FIGURE 8 - CA1 statistics only
%  Layout: 8 x 3
%    Col 1 : FR histogram + mean FR value
%    Col 2 : Pairwise CC heatmap
%    Col 3 : PSD
% ======================================================================

ca1FR = {CA1PCFiringRates, CA1AACFiringRates, CA1BCFiringRates, ...
         CA1BCCCKFiringRates, CA1BisCFiringRates, CA1OLMFiringRates, ...
         CA1TLFiringRates, CA1NGFiringRates};

ca1FRBins = [num_bins_CA1PC, num_bins_CA1AAC, num_bins_CA1BC, ...
             num_bins_CA1BCCCK, num_bins_CA1BisC, num_bins_CA1OLM, ...
             num_bins_CA1TL, num_bins_CA1NG];

ca1CC = {CC_CA1PC, CC_CA1AAC, CC_CA1BC, CC_CA1BCCCK, ...
         CC_CA1BisC, CC_CA1OLM, CC_CA1TL, CC_CA1NG};

ca1PsdF = {f_psd_PC, f_psd_AAC, f_psd_BC, f_psd_BCCCK, ...
           f_psd_BisC, f_psd_OLM, f_psd_TL, f_psd_NG};

ca1PsdP = {Pxx_psd_PC, Pxx_psd_AAC, Pxx_psd_BC, Pxx_psd_BCCCK, ...
           Pxx_psd_BisC, Pxx_psd_OLM, Pxx_psd_TL, Pxx_psd_NG};

figure(8); clf;
set(gcf, 'Units', 'normalized', 'Position', [0.02, 0.05, 0.82, 0.88]);

for k = 1:numel(ca1Names)
    frIdx  = (k - 1) * 3 + 1;
    ccIdx  = (k - 1) * 3 + 2;
    psdIdx = (k - 1) * 3 + 3;

    %% -------------------- FR histogram --------------------
    subplot(8, 3, frIdx);

    data = ca1FR{k};
    data = data(isfinite(data));

    if isempty(data)
        meanFR = NaN;
        xlim([0 1]);
        ylim([0 1]);
    else
        histogram(data, ca1FRBins(k), ...
            'FaceColor', [0.7 0.7 0.7], ...
            'EdgeColor', 'none', ...
            'LineStyle', 'none');
        meanFR = mean(data);
    end

    ax = gca;
    ax.Box = 'off';
    ax.XColor = 'none';
    ax.YColor = 'none';
    ax.XTick = [];
    ax.YTick = [];
    ax.TickLength = [0 0];

    if k == 1
        title('FR', 'FontSize', title_size);
    end

    text(-0.08, 0.5, ca1Names{k}, ...
        'Units', 'normalized', ...
        'Rotation', 90, ...
        'HorizontalAlignment', 'center', ...
        'VerticalAlignment', 'middle', ...
        'FontSize', title_size, ...
        'Color', 'k', ...
        'Clipping', 'off');

    text(0.88, 0.85, sprintf('%.2f', meanFR), ...
        'Units', 'normalized', ...
        'HorizontalAlignment', 'right', ...
        'VerticalAlignment', 'top', ...
        'FontSize', title_size, ...
        'Color', 'k', ...
        'Clipping', 'off');

    if k == numel(ca1Names)
        text(0.5, -0.35, 'FR (Hz)', ...
            'Units', 'normalized', ...
            'HorizontalAlignment', 'center', ...
            'VerticalAlignment', 'top', ...
            'FontSize', 15, ...
            'Color', 'k', ...
            'Clipping', 'off');
    end
    %% CA1 PC FR decrease to 2.99Hz instead of >3.5Hz (legend)

    %% -------------------- Pairwise CC --------------------
    subplot(8, 3, ccIdx);

    imagesc(lagAxis, distAxis, abs(ca1CC{k}));
    axis xy;
    caxis(climAbs);
    xlim([-1500 1500]);
    ylim([-5 5]);

    ax = gca;
    ax.Box = 'off';
    ax.XColor = 'none';
    ax.YColor = 'none';
    ax.XTick = [];
    ax.YTick = [];
    ax.TickLength = [0 0];

    if k == 1
        title('Pairwise CC', 'FontSize', title_size);
    end

    if k == numel(ca1Names)
        for t = [-1500 -750 0 750 1500]
        text((t + 1500) / 3000, -0.16, sprintf('%g', t), ...
                'Units', 'normalized', ...
                'HorizontalAlignment', 'center', ...
                'VerticalAlignment', 'top', ...
                'FontSize', 12, ...
                'Color', 'k', ...
                'Clipping', 'off');
        end

        text(0.5, -0.43, 'Lag (ms)', ...
            'Units', 'normalized', ...
            'HorizontalAlignment', 'center', ...
            'VerticalAlignment', 'top', ...
            'FontSize', 15, ...
            'Color', 'k', ...
            'Clipping', 'off');
    end

    %% -------------------- PSD --------------------
    subplot(8, 3, psdIdx);

    validIdx = ca1PsdF{k} > 0 & ca1PsdP{k} > 0;

    loglog(ca1PsdF{k}(validIdx), ca1PsdP{k}(validIdx), ...
        'k', 'LineWidth', 0.5);
    xlim([0.2 60]);

    ax = gca;
    ax.Box = 'off';
    ax.XColor = 'none';
    ax.YColor = 'none';
    ax.XTick = [];
    ax.YTick = [];
    ax.TickLength = [0 0];

    if k == 1
        title('PSD', 'FontSize', title_size);
    end

    if k == numel(ca1Names)
        psdTicks = [0.1 1 10 60];

        for t = psdTicks
            xPosition = (log10(t) - log10(0.1)) / ...
                        (log10(60) - log10(0.1));

            text(xPosition, -0.16, sprintf('%g', t), ...
                'Units', 'normalized', ...
                'HorizontalAlignment', 'center', ...
                'VerticalAlignment', 'top', ...
                'FontSize', 12, ...
                'Color', 'k', ...
                'Clipping', 'off');
        end

        text(0.5, -0.43, 'Freq (Hz)', ...
            'Units', 'normalized', ...
            'HorizontalAlignment', 'center', ...
            'VerticalAlignment', 'top', ...
            'FontSize', 15, ...
            'Color', 'k', ...
            'Clipping', 'off');
    end
end