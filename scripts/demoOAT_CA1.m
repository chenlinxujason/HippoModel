
clear
clc
clear
close all
initOAT;

%% Define necessary variables for generationg plot and histogram
alp = 0.6;
low = 10000;up = 13000;% 3 sec
sz = 1;

tickStep = 1000;  % 1 seconds in ms
myTicks = low : tickStep : up;
myTickLabels_s = myTicks / 1000;% in second

num_bins = 20;% for histogram
title_size = 8.6;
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

% fig1= figure(1);
% subplot(3,1,1)
% % scatter(spkData_CA1PC(1,:), spkData_CA1PC(2,:), sz,'k','filled');
% scatter(spkTimes_CA1PC,spkCA1PC_y,sz,'k','filled');ylabel('Dorso-Ventral(mm)','FontSize',6.5);
% alpha(0.5);xlim([low,up]);
% title('CA1 PC');
% 
% subplot(3,1,2)
% % scatter(spkData_CA1BC(1,:), spkData_CA1BC(2,:), sz,'k','filled');
% scatter(spkTimes_CA1BC,spkCA1BC_y, sz,'k','filled');
% alpha(0.4);xlim([low,up]);
% %xlim([low,up]);
% title('CA1 BC');
% 
% subplot(3,1,3)
% plot(we,y,'r');hold on;plot(wi,y,'b');title('CA1 Synaptic weight');
% ylabel('Dorsal Ventral Position(mm)');xlabel('Synaptic Weight');
% legend('Excitatory Connection(k=-0.028)','Inhibitory Connection(k=0.012)');
% 

%% Raster plot - layer based
% fig1 = figure(1); % check pattern
% %% Subplot 1: SLM layer (NG in grey)
% subplot(4,1,1)
% scatter(spkTimes_CA1NG, spkCA1NG_y, sz, [0.5 0.5 0.5], 'filled'); % grey color
% title('SLM', 'FontSize', title_size);legend('NG');
% xlim([low, up]);
% set(gca, 'XTick', []);  % Remove x-axis ticks
% 
% %% Subplot 2: SR layer (BC in red and BCCCK in orange)
% subplot(4,1,2)
% hold on;
% scatter(spkTimes_CA1BC, spkCA1BC_y, sz, 'r', 'filled'); % red for BC
% hold on;
% scatter(spkTimes_CA1BCCCK, spkCA1BCCCK_y, sz, [1 0.5 0], 'filled');% orange for CCK
% hold off;
% title('SR', 'FontSize', title_size);legend('BC','BCCCK');
% xlim([low, up]);
% set(gca, 'XTick', []);
% 
% %% Subplot 3: SP layer (PC in black and AAC in green)
% subplot(4,1,3)
% scatter(spkTimes_CA1PC, spkCA1PC_y, sz, 'k', 'filled'); % black for PC
% hold on;
% scatter(spkTimes_CA1AAC, spkCA1AAC_y, sz, 'g', 'filled'); % green for AAC
% hold off;
% title('SP', 'FontSize', title_size);legend('PC','AAC');
% xlim([low, up]);
% set(gca, 'XTick', []);
% 
% %% Subplot 4: SO layer BisC, OLM, TL (light blue, dark blue, and purple)
% subplot(4,1,4)
% scatter(spkTimes_CA1BisC, spkCA1BisC_y, sz, [0.68, 0.85, 0.90], 'filled');% Light blue for BisC
% hold on;
% scatter(spkTimes_CA1OLM, spkCA1OLM_y, sz, [0, 0, 0.8], 'filled');% Dark blue for OLM
% hold on;
% scatter(spkTimes_CA1TL, spkCA1TL_y, sz, [0.5, 0, 0.5], 'filled');% Purple for TL
% hold off;
% title('SO', 'FontSize', title_size);legend('BisC','OLM','TL');
% xlim([low, up]);
% % Set x-axis ticks and labels only for the last subplot
% xticks(tick_positions);
% xticklabels(tick_labels);
% xlabel('Time(sec)');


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

CA1PCFiringRates    = calculateFiringRates(spkData_CA1PC,    frlow, frhigh);
CA1PCISIs           = calculateISIs(spkData_CA1PC,           frlow, frhigh);

CA1BCFiringRates    = calculateFiringRates(spkData_CA1BC,    frlow, frhigh);
CA1BCISIs           = calculateISIs(spkData_CA1BC,           frlow, frhigh);

CA1AACFiringRates   = calculateFiringRates(spkData_CA1AAC,   frlow, frhigh);
CA1AACISIs          = calculateISIs(spkData_CA1AAC,          frlow, frhigh);

CA1BCCCKFiringRates = calculateFiringRates(spkData_CA1BCCCK, frlow, frhigh);
CA1BCCCKISIs        = calculateISIs(spkData_CA1BCCCK,        frlow, frhigh);

CA1BisCFiringRates  = calculateFiringRates(spkData_CA1BisC,  frlow, frhigh);
CA1BisCISIs         = calculateISIs(spkData_CA1BisC,         frlow, frhigh);

CA1OLMFiringRates   = calculateFiringRates(spkData_CA1OLM,   frlow, frhigh);
CA1OLMISIs          = calculateISIs(spkData_CA1OLM,          frlow, frhigh);

CA1TLFiringRates    = calculateFiringRates(spkData_CA1TL,    frlow, frhigh);
CA1TLISIs           = calculateISIs(spkData_CA1TL,           frlow, frhigh);

CA1NGFiringRates    = calculateFiringRates(spkData_CA1NG,    frlow, frhigh);
CA1NGISIs           = calculateISIs(spkData_CA1NG,           frlow, frhigh);


%% Calculate cross correlation and PSD
binMS = 5; % 5ms, match with C++

% ---------------- Cross-correlation settings ----------------
sres   = 0.05;     % mm
twidth = 1500;     % ms (half-width)
ymin     = 0; 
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
%  FIGURE 7 – same as figure 6 but with a PSD column (col 9) added
%  Layout: 9 x 10
%    Col 1-5 : Raster
%    Col 6   : FR histogram
%    Col 7   : ISI histogram
%    Col 8   : Pairwise CC heatmap (abs)
%    Col 9   : PSD
%    Col 10  : (reserved for colorbar on last row)
%  CA1PC uses 2 rows; others use 1 row each → 9 rows total.
% ======================================================================

figure(7); clf;
set(gcf, 'Units', 'normalized', 'Position', [0.02, 0.05, 0.96, 0.88]);

% -------------------- CA1PC (rows 1-2) --------------------
subplot(9,10,[1 2 3 4 5 11 12 13 14 15]);
scatter(spkTimes_CA1PC, spkCA1PC_y, sz, 'k', 'filled'); alpha(alp);
ylabel('CA1PC', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca,'XTick',[]);

subplot(9,10,16);
data = CA1PCFiringRates(isfinite(CA1PCFiringRates));
h = histogram(data, 50);
E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
title('FR', 'FontSize', title_size);
xlim([0,5]);

subplot(9,10,17);
data = CA1PCISIs(isfinite(CA1PCISIs));
h = histogram(data, num_bins_CA1PC_ISI);
E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
title('ISI', 'FontSize', title_size);

subplot(9,10,18);
imagesc(lagAxis, distAxis, abs(CC_CA1PC)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);
title('Pairwise CC', 'FontSize', title_size);

subplot(9,10,19);
plot(f_psd_PC, Pxx_psd_PC, 'k', 'LineWidth', 1.2);
xlim([0.097,55]); box on;
set(gca,'XTick',[]);
title('PSD', 'FontSize', title_size);

% -------------------- Row 3: CA1BC --------------------
subplot(9,10,[21 22 23 24 25]);
scatter(spkTimes_CA1BC, spkCA1BC_y, sz, 'k', 'filled'); alpha(alp);
ylabel('CA1BC', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca,'XTick',[]);

subplot(9,10,26);
data = CA1BCFiringRates(isfinite(CA1BCFiringRates));
h = histogram(data, num_bins_CA1BC); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;

subplot(9,10,27);
data = CA1BCISIs(isfinite(CA1BCISIs));
h = histogram(data, num_bins_CA1BC_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;

subplot(9,10,28);
imagesc(lagAxis, distAxis, abs(CC_CA1BC)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);

subplot(9,10,29);
plot(f_psd_BC, Pxx_psd_BC, 'k', 'LineWidth', 1.2);
xlim([0.097,55]); box on;
set(gca,'XTick',[]);

% -------------------- Row 4: CA1AAC --------------------
subplot(9,10,[31 32 33 34 35]);
scatter(spkTimes_CA1AAC, spkCA1AAC_y, sz, 'k', 'filled'); alpha(alp);
ylabel('CA1AAC', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca,'XTick',[]);

subplot(9,10,36);
data = CA1AACFiringRates(isfinite(CA1AACFiringRates));
h = histogram(data, num_bins_CA1AAC); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;

subplot(9,10,37);
data = CA1AACISIs(isfinite(CA1AACISIs));
h = histogram(data, num_bins_CA1AAC_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;

subplot(9,10,38);
imagesc(lagAxis, distAxis, abs(CC_CA1AAC)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);

subplot(9,10,39);
plot(f_psd_AAC, Pxx_psd_AAC, 'k', 'LineWidth', 1.2);
xlim([0.097,55]); box on;
set(gca,'XTick',[]);

% -------------------- Row 5: CA1BCCCK --------------------
subplot(9,10,[41 42 43 44 45]);
scatter(spkTimes_CA1BCCCK, spkCA1BCCCK_y, sz, 'k', 'filled'); alpha(alp);
ylabel('CA1BCCCK', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca,'XTick',[]);

subplot(9,10,46);
data = CA1BCCCKFiringRates(isfinite(CA1BCCCKFiringRates));
h = histogram(data, num_bins_CA1BCCCK); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;

subplot(9,10,47);
data = CA1BCCCKISIs(isfinite(CA1BCCCKISIs));
h = histogram(data, num_bins_CA1BCCCK_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;

subplot(9,10,48);
imagesc(lagAxis, distAxis, abs(CC_CA1BCCCK)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);

subplot(9,10,49);
plot(f_psd_BCCCK, Pxx_psd_BCCCK, 'k', 'LineWidth', 1.2);
xlim([0.097,55]); box on;
set(gca,'XTick',[]);

% -------------------- Row 6: CA1BisC --------------------
subplot(9,10,[51 52 53 54 55]);
scatter(spkTimes_CA1BisC, spkCA1BisC_y, sz, 'k', 'filled'); alpha(alp);
ylabel('CA1BisC', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca,'XTick',[]);

subplot(9,10,56);
data = CA1BisCFiringRates(isfinite(CA1BisCFiringRates));
h = histogram(data, num_bins_CA1BisC); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;

subplot(9,10,57);
data = CA1BisCISIs(isfinite(CA1BisCISIs));
h = histogram(data, num_bins_CA1BisC_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;

subplot(9,10,58);
imagesc(lagAxis, distAxis, abs(CC_CA1BisC)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);

subplot(9,10,59);
plot(f_psd_BisC, Pxx_psd_BisC, 'k', 'LineWidth', 1.2);
xlim([0.097,55]); box on;
set(gca,'XTick',[]);

% -------------------- Row 7: CA1OLM --------------------
subplot(9,10,[61 62 63 64 65]);
scatter(spkTimes_CA1OLM, spkCA1OLM_y, sz, 'k', 'filled'); alpha(alp);
ylabel('CA1OLM', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca,'XTick',[]);

subplot(9,10,66);
data = CA1OLMFiringRates(isfinite(CA1OLMFiringRates));
h = histogram(data, num_bins_CA1OLM); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;

subplot(9,10,67);
data = CA1OLMISIs(isfinite(CA1OLMISIs));
h = histogram(data, num_bins_CA1OLM_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;

subplot(9,10,68);
imagesc(lagAxis, distAxis, abs(CC_CA1OLM)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);

subplot(9,10,69);
plot(f_psd_OLM, Pxx_psd_OLM, 'k', 'LineWidth', 1.2);
xlim([0.097,55]); box on;
set(gca,'XTick',[]);

% -------------------- Row 8: CA1TL --------------------
subplot(9,10,[71 72 73 74 75]);
scatter(spkTimes_CA1TL, spkCA1TL_y, sz, 'k', 'filled'); alpha(alp);
ylabel('CA1TL', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca,'XTick',[]);

subplot(9,10,76);
data = CA1TLFiringRates(isfinite(CA1TLFiringRates));
h = histogram(data, num_bins_CA1TL); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;

subplot(9,10,77);
data = CA1TLISIs(isfinite(CA1TLISIs));
h = histogram(data, num_bins_CA1TL_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;

subplot(9,10,78);
imagesc(lagAxis, distAxis, abs(CC_CA1TL)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);

subplot(9,10,79);
plot(f_psd_TL, Pxx_psd_TL, 'k', 'LineWidth', 1.2);
xlim([0.097,55]); box on;
set(gca,'XTick',[]);

% -------------------- Row 9: CA1NG --------------------
subplot(9,10,[81 82 83 84 85]);
scatter(spkTimes_CA1NG, spkCA1NG_y, sz, 'k', 'filled'); alpha(alp);
ylabel('CA1NG', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
xticks(tick_positions); xticklabels(tick_labels);
xlabel('Time (sec)');

subplot(9,10,86);
data = CA1NGFiringRates(isfinite(CA1NGFiringRates));
h = histogram(data, num_bins_CA1NG); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
xlabel('FR (Hz)');

subplot(9,10,87);
data = CA1NGISIs(isfinite(CA1NGISIs));
h = histogram(data, num_bins_CA1NG_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
xlabel('ISI (ms)');

ax_cc_last7 = subplot(9,10,88);
imagesc(lagAxis, distAxis, abs(CC_CA1NG));
axis xy; caxis(climAbs);
xlabel('Lag (ms)');
xlim([-300,300]); ylim([-1,1]);

subplot(9,10,89);
plot(f_psd_NG, Pxx_psd_NG, 'k', 'LineWidth', 1.2);
xlim([0.097,55]); box on;
xlabel('Freq (Hz)');

% subplot(9,10,90); axis off;
% cb7 = colorbar(ax_cc_last7);
% cb7.Location = 'eastoutside';
% 
% cbpos = cb7.Position;
% cb7.Position = [cbpos(1)+0.055, cbpos(2), cbpos(3), cbpos(4)];



% ---- Colorbar in col 10 of row 10 ----
ax_cb = subplot(9,10,90);   % get the target slot
pos_cb = ax_cb.Position;
delete(ax_cb);                % remove dummy axes, so no weird label

cb7 = colorbar(ax_cc_last7);
cb7.Units = 'normalized';

w = pos_cb(3) * 0.15;         % 0.2 = narrower; try 0.15
x = pos_cb(1) + (pos_cb(3) - w)/2;

cb7.Position = [x-0.025, pos_cb(2), w, pos_cb(4)];%x-0.01, shift more left