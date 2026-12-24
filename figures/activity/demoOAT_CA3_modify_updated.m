clear
clc
clear
close all
initOAT;

%% Define necessary variables for generationg plot and histogram
alp = 0.25;

low = 10000;up = 13000; % in ms
tickStep = 1000;  % 1 seconds in ms
myTicks = low : tickStep : up;
myTickLabels_s = myTicks / 1000;% in second

%% Calculate tick positions and labels based on 'low' and 'up'
num_ticks = 6; % You can change this to increase/decrease the number of ticks
tick_positions = linspace(low, up, num_ticks);
tick_labels = arrayfun(@num2str, linspace(low/1000, up/1000, num_ticks), 'UniformOutput', false);


% 20 sec
sz = 3;% 
num_bins = 20;% for histogram
title_size = 18;

%% read neuron index location
% User need to include 'locs_.dat' within '.../scripts'
locsMEC = 'locs_MEC.dat'; locsLEC = 'locs_LEC.dat';
locsDGGC = 'locs_DGGC.dat';

locsCA3PC = 'locs_CA3PC.dat';locsCA3BC = 'locs_CA3BC.dat';
locsCA3AAC = 'locs_CA3AAC.dat';locsCA3BCCCK = 'locs_CA3BCCCK.dat';
locsCA3BisC = 'locs_CA3BisC.dat';locsCA3OLM = 'locs_CA3OLM.dat';
locsCA3TL = 'locs_CA3TL.dat';locsCA3MFA = 'locs_CA3MFA.dat';


%% Read Simulated Data
SR_MEC = SpikeReader('../results/spk_EC_MEC.dat');
spkData_MEC = SR_MEC.readSpikes(-1);
[locs_x_MEC,locs_y_MEC,spkMEC_x,spkMEC_y,spkTimes_MEC] = ...
    AccessLocationData(locsMEC,spkData_MEC);

SR_LEC = SpikeReader('../results/spk_EC_LEC.dat');
spkData_LEC = SR_LEC.readSpikes(-1);
[locs_x_LEC,locs_y_LEC,spkLEC_x,spkLEC_y,spkTimes_LEC] = ...
    AccessLocationData(locsLEC,spkData_LEC);

SR_DGGC = SpikeReader('../results/spk_DG_GC.dat');
spkData_DGGC = SR_DGGC.readSpikes(-1); % binWindowMs
[locs_x_DGGC,locs_y_DGGC,spkDGGC_x,spkDGGC_y,spkTimes_DGGC] = ...
    AccessLocationData(locsDGGC,spkData_DGGC);

SR_CA3AAC = SpikeReader('../results/spk_CA3_AAC.dat');
spkData_CA3AAC = SR_CA3AAC.readSpikes(-1);
[locs_x_CA3AAC,locs_y_CA3AAC,spkCA3AAC_x,spkCA3AAC_y,spkTimes_CA3AAC] = ...
    AccessLocationData(locsCA3AAC,spkData_CA3AAC);

SR_CA3PC = SpikeReader('../results/spk_CA3_PC.dat');
spkData_CA3PC = SR_CA3PC.readSpikes(-1);
[locs_x_CA3PC,locs_y_CA3PC,spkCA3PC_x,spkCA3PC_y,spkTimes_CA3PC] = ...
    AccessLocationData(locsCA3PC,spkData_CA3PC);

SR_CA3BC = SpikeReader('../results/spk_CA3_BC.dat');
spkData_CA3BC = SR_CA3BC.readSpikes(-1);
[locs_x_CA3BC,locs_y_CA3BC,spkCA3BC_x,spkCA3BC_y,spkTimes_CA3BC] = ...
    AccessLocationData(locsCA3BC,spkData_CA3BC);

SR_CA3BCCCK = SpikeReader('../results/spk_CA3_BCCCK.dat');
spkData_CA3BCCCK = SR_CA3BCCCK.readSpikes(-1);
[locs_x_CA3BCCCK,locs_y_CA3BCCCK,spkCA3BCCCK_x,spkCA3BCCCK_y,spkTimes_CA3BCCCK] = ...
    AccessLocationData(locsCA3BCCCK,spkData_CA3BCCCK);

SR_CA3BisC = SpikeReader('../results/spk_CA3_BisC.dat');
spkData_CA3BisC = SR_CA3BisC.readSpikes(-1);
[locs_x_CA3BisC,locs_y_CA3BisC,spkCA3BisC_x,spkCA3BisC_y,spkTimes_CA3BisC] = ...
    AccessLocationData(locsCA3BisC,spkData_CA3BisC);

SR_CA3OLM = SpikeReader('../results/spk_CA3_OLM.dat');
spkData_CA3OLM = SR_CA3OLM.readSpikes(-1);
[locs_x_CA3OLM,locs_y_CA3OLM,spkCA3OLM_x,spkCA3OLM_y,spkTimes_CA3OLM] = ...
    AccessLocationData(locsCA3OLM,spkData_CA3OLM);

SR_CA3TL = SpikeReader('../results/spk_CA3_TL.dat');
spkData_CA3TL = SR_CA3TL.readSpikes(-1);
[locs_x_CA3TL,locs_y_CA3TL,spkCA3TL_x,spkCA3TL_y,spkTimes_CA3TL] = ...
    AccessLocationData(locsCA3TL,spkData_CA3TL);

SR_CA3MFA = SpikeReader('../results/spk_CA3_MFA.dat');
spkData_CA3MFA = SR_CA3MFA.readSpikes(-1);
[locs_x_CA3MFA,locs_y_CA3MFA,spkCA3MFA_x,spkCA3MFA_y,spkTimes_CA3MFA] = ...
    AccessLocationData(locsCA3MFA,spkData_CA3MFA);


%% Check CA3PC current and voltage
% nR_CA3PC = NeuronReader('../results/n_CA3_PC.dat');
% Values_CA3PC = nR_CA3PC.readValues;
% voltage_CA3PC = Values_CA3PC.v;
% current_CA3PC = Values_CA3PC.I;
% recovery_CA3PC = Values_CA3PC.u;


%% 
fig1= figure(1);
subplot(3,1,1)
scatter(spkTimes_MEC,spkMEC_y,sz,'k','filled');ylabel('Dorso-Ventral(mm)','FontSize',12);
alpha(0.4);xlim([low,up]);title('MECII SC');

subplot(3,1,2)
scatter(spkTimes_CA3PC,spkCA3PC_y,sz,'k','filled');ylabel('Dorso-Ventral(mm)','FontSize',12);
alpha(0.4);xlim([low,up]);
title('CA3 PC');

subplot(3,1,3)
scatter(spkTimes_CA3BC,spkCA3BC_y, sz,'k','filled');ylabel('Dorso-Ventral(mm)','FontSize',12);
alpha(0.3);xlim([low,up]);title('CA3 BC');




%% figure2 is to check voltage trace across the whole simulation
% fig2 = figure(2);
% startTimes = 0:10000:110000;  % [0, 10000, 20000, ..., 110000]

% Number of subplots will be the same as the length of startTimes
% nSubplots = length(startTimes);

% figure;  % Open a new figure
% 
% for i = 1:nSubplots
%     subplot(nSubplots, 1, i);                    % (rows, columns, index)
%     plot(voltage_CA3PC(110, :));                 % Plot the full trace
%     title(['CA3 PC voltage, neuron 110: ' ...
%            num2str(startTimes(i)) ' to ' ...
%            num2str(startTimes(i) + 1000)]);
%     xlabel('Time (ms)');
%     ylabel('PSP (mV)');
%     xlim([startTimes(i), startTimes(i) + 1000]); % Limit the x-axis
% end



%% Read real data
% % Data is from another directory, so using the full path
spkCA3_real = readtable('~/CARLsim/projects/grid_cells/File1-spikes(20150320 - CA3 only).xlsx');
channels = spkCA3_real.Channel;  % Channel column
units = spkCA3_real.Unit;        % Unit column
CA3timestamps = spkCA3_real.Timestamp;  % Timestamp column
CA3timestamps = CA3timestamps*1000;% covert to ms

% Generate unique neuron indices based on Channel and Unit
[~, ~, CA3neuron_indices] = unique([channels units], 'rows');

% Create the 2-row matrix
CA3_realdata = [CA3timestamps'; CA3neuron_indices'];
num_CA3neurons = max(CA3neuron_indices);

%% Compare real and simulated data

% num_simCA3PC = max(spkData_CA3PC(2, :)); % Number of neurons in simulated data
% 
% % Randomly sample a subset of simulated neurons
% random_seed = 242; % Modify this as needed
% rng(random_seed);
% num_random_samples = 10; % Placeholder for future use
% 
% num_sample_neurons = min(num_CA3neurons, num_simCA3PC); % Match the real data neuron count
% sampled_neurons = randperm(num_simCA3PC, num_sample_neurons);
% 
% % Filter the simulated data for the sampled neurons
% sampled_sim_indices = ismember(spkData_CA3PC(2, :), sampled_neurons);
% sampled_spkData_CA3PC = spkData_CA3PC(:, sampled_sim_indices); % Filtered simulated data
% sampled_spkTimes_CA3PC = spkTimes_CA3PC(sampled_sim_indices);  % Corresponding spike times
% sampled_spkCA3PC_y = spkCA3PC_y(sampled_neurons);              % Corresponding neuron locations
% 
% % Compare spike rates (real vs. simulated)
% real_firing_rates = histcounts(CA3_realdata(2, :), 1:num_CA3neurons+1) / (max(CA3timestamps) / 1000); % Spikes per second
% sim_firing_rates = histcounts(sampled_spkData_CA3PC(2, :), 1:num_sample_neurons+1) / (max(sampled_spkData_CA3PC(1, :)) / 1000); % Spikes per second

% fig4 = figure(4); 
% subplot(2,2,1);
% scatter(CA3_realdata(1, :), CA3_realdata(2, :), 10, 'r', 'filled', 'MarkerFaceAlpha', 0.3); % Real data
% xlabel('Time (ms)');
% ylabel('Neuron Index');
% title('Raster Plot (Real Data)');
% xlim([min(CA3timestamps), max(CA3timestamps)]);
% ylim([0, num_CA3neurons + 1]);
% set(gca, 'YDir', 'reverse'); % Flip Y-axis for raster plot style
% 
% subplot(2,2,2);
% scatter(1:num_CA3neurons, real_firing_rates, 15, 'r', 'filled'); hold on;
% scatter(1:num_sample_neurons, sim_firing_rates, 15, 'b', 'filled');
% xlabel('Neuron Index');
% ylabel('Firing Rate (Hz)');
% legend('Real Data', 'Simulated Data');
% title('Firing Rate Comparison');
% grid on;
% 
% subplot(2,2,3);
% scatter(sampled_spkData_CA3PC(1, :), sampled_spkData_CA3PC(2, :), 10, 'b', 'filled', 'MarkerFaceAlpha', 0.3); % Simulated data
% xlabel('Time (ms)');
% ylabel('Neuron Index');
% title('Raster Plot (Simulated Data)');
% xlim([min(sampled_spkData_CA3PC(1, :)), max(sampled_spkData_CA3PC(1, :))]);
% ylim([0, num_sample_neurons + 1]);
% set(gca, 'YDir', 'reverse'); % Flip Y-axis for raster plot style
% 
% subplot(2,2,4);
% scatter(1:num_CA3neurons, real_firing_rates, 15, 'r', 'filled'); hold on;
% scatter(1:num_sample_neurons, sim_firing_rates, 15, 'b', 'filled');
% xlabel('Neuron Index');
% ylabel('Firing Rate (Hz)');
% legend('Real Data', 'Simulated Data');
% title('Firing Rate Comparison');

%% figure5 - check pattern
fig5 = figure(5); 
subplot(9,1,[1,2])
scatter(spkTimes_CA3PC,spkCA3PC_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
alpha(0.5);title('CA3 PC','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

subplot(9,1,3)
scatter(spkTimes_CA3BC,spkCA3BC_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
alpha(0.4);
title('CA3 BC','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

subplot(9,1,4)
scatter(spkTimes_CA3AAC,spkCA3AAC_y, sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
title('CA3 AAC','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

subplot(9,1,5)
scatter(spkTimes_CA3BCCCK,spkCA3BCCCK_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
title('CA3 Basket CCK','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

subplot(9,1,6)
scatter(spkTimes_CA3BisC,spkCA3BisC_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
title('CA3 Bistratified','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

subplot(9,1,7)
scatter(spkTimes_CA3OLM,spkCA3OLM_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
title('CA3 OLM','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

subplot(9,1,8)
scatter(spkTimes_CA3TL,spkCA3TL_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
title('CA3 TL','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

subplot(9,1,9)
scatter(spkTimes_CA3MFA,spkCA3MFA_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
title('CA3 MFA','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
xticks(tick_positions);
xticklabels(tick_labels);
xlabel('Time(sec)');


%% Calculate firing rate and ISI in 3 sec windows, same as raster plot length
% MECFiringRates  = calculateFiringRates(spkData_MEC,  low, up);
% MECISIs         = calculateISIs(spkData_MEC,         low, up);
% 
% LECFiringRates  = calculateFiringRates(spkData_LEC,  low, up);
% LECISIs         = calculateISIs(spkData_LEC,         low, up);
% 
% DGGCFiringRates = calculateFiringRates(spkData_DGGC, low, up);
% DGGCISIs        = calculateISIs(spkData_DGGC,        low, up);
% 
% CA3PCFiringRates    = calculateFiringRates(spkData_CA3PC,    low, up);
% CA3PCISIs           = calculateISIs(spkData_CA3PC,           low, up);
% 
% CA3BCFiringRates    = calculateFiringRates(spkData_CA3BC,    low, up);
% CA3BCISIs           = calculateISIs(spkData_CA3BC,           low, up);
% 
% CA3AACFiringRates   = calculateFiringRates(spkData_CA3AAC,   low, up);
% CA3AACISIs          = calculateISIs(spkData_CA3AAC,          low, up);
% 
% CA3BCCCKFiringRates = calculateFiringRates(spkData_CA3BCCCK, low, up);
% CA3BCCCKISIs        = calculateISIs(spkData_CA3BCCCK,        low, up);
% 
% CA3BisCFiringRates  = calculateFiringRates(spkData_CA3BisC,  low, up);
% CA3BisCISIs         = calculateISIs(spkData_CA3BisC,         low, up);
% 
% CA3OLMFiringRates   = calculateFiringRates(spkData_CA3OLM,   low, up);
% CA3OLMISIs          = calculateISIs(spkData_CA3OLM,          low, up);
% 
% CA3TLFiringRates    = calculateFiringRates(spkData_CA3TL,    low, up);
% CA3TLISIs           = calculateISIs(spkData_CA3TL,           low, up);
% 
% CA3MFAFiringRates   = calculateFiringRates(spkData_CA3MFA,   low, up);
% CA3MFAISIs          = calculateISIs(spkData_CA3MFA,          low, up);

%% Calculate firing rate and ISI in 10 sec windows
frlow = 10000;
frhigh  = 20000;   % 10 s window

% CA3PCFiringRates    = calculateFiringRates(spkData_CA3PC,    frlow, frhigh);
CA3PCFiringRates    = calculateFiringRates(spkData_CA3PC,    frlow, 20000);%20 s windows just for CA3PC
% CA3PCISIs           = calculateISIs(spkData_CA3PC,           frlow, frhigh);

CA3BCFiringRates    = calculateFiringRates(spkData_CA3BC,    frlow, frhigh);
% CA3BCISIs           = calculateISIs(spkData_CA3BC,           frlow, frhigh);

CA3AACFiringRates   = calculateFiringRates(spkData_CA3AAC,   frlow, frhigh);
% CA3AACISIs          = calculateISIs(spkData_CA3AAC,          frlow, frhigh);

CA3BCCCKFiringRates = calculateFiringRates(spkData_CA3BCCCK, frlow, frhigh);
% CA3BCCCKISIs        = calculateISIs(spkData_CA3BCCCK,        frlow, frhigh);

CA3BisCFiringRates  = calculateFiringRates(spkData_CA3BisC,  frlow, frhigh);
% CA3BisCISIs         = calculateISIs(spkData_CA3BisC,         frlow, frhigh);

CA3OLMFiringRates   = calculateFiringRates(spkData_CA3OLM,   frlow, frhigh);
% CA3OLMISIs          = calculateISIs(spkData_CA3OLM,          frlow, frhigh);

CA3TLFiringRates    = calculateFiringRates(spkData_CA3TL,    frlow, frhigh);
% CA3TLISIs           = calculateISIs(spkData_CA3TL,           frlow, frhigh);

CA3MFAFiringRates   = calculateFiringRates(spkData_CA3MFA,   frlow, frhigh);
% CA3MFAISIs          = calculateISIs(spkData_CA3MFA,          frlow, frhigh);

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
[CC_CA3PC,    distAxis, lagAxis] = autocorr2d_pairwise(spkTimes_CA3PC,    spkCA3PC_y,    low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_CA3BC,    ~,        ~      ] = autocorr2d_pairwise(spkTimes_CA3BC,    spkCA3BC_y,    low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_CA3AAC,   ~,        ~      ] = autocorr2d_pairwise(spkTimes_CA3AAC,   spkCA3AAC_y,   low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_CA3BCCCK, ~,        ~      ] = autocorr2d_pairwise(spkTimes_CA3BCCCK, spkCA3BCCCK_y, low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_CA3BisC,  ~,        ~      ] = autocorr2d_pairwise(spkTimes_CA3BisC,  spkCA3BisC_y,  low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_CA3OLM,   ~,        ~      ] = autocorr2d_pairwise(spkTimes_CA3OLM,   spkCA3OLM_y,   low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_CA3TL,    ~,        ~      ] = autocorr2d_pairwise(spkTimes_CA3TL,    spkCA3TL_y,    low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_CA3MFA,   ~,        ~      ] = autocorr2d_pairwise(spkTimes_CA3MFA,   spkCA3MFA_y,   low, up, binMS, sres, ymin, ymax, maxDist, twidth);

% Shared clim for abs(CC) heatmaps (robust)
allAbs = [abs(CC_CA3PC(:)); abs(CC_CA3BC(:)); abs(CC_CA3AAC(:)); abs(CC_CA3BCCCK(:)); ...
          abs(CC_CA3BisC(:)); abs(CC_CA3OLM(:)); abs(CC_CA3TL(:)); abs(CC_CA3MFA(:))];
allAbs = allAbs(isfinite(allAbs));
cAbs = prctile(allAbs, 99);
if isempty(cAbs) || ~isfinite(cAbs) || cAbs <= 0, cAbs = 1e-3; end
climAbs = [0 cAbs];


%% ---- define histogram bins per neuron (easy to adjust) ----
num_bins_CA3PC     = 20;  num_bins_CA3PC_ISI     = 20;
num_bins_CA3BC     = 20;  num_bins_CA3BC_ISI     = 20;
num_bins_CA3AAC    = 20;  num_bins_CA3AAC_ISI    = 20;
num_bins_CA3BCCCK  = 20;  num_bins_CA3BCCCK_ISI  = 20;
num_bins_CA3BisC   = 20;  num_bins_CA3BisC_ISI   = 20;
num_bins_CA3OLM    = 20;  num_bins_CA3OLM_ISI    = 20;
num_bins_CA3TL     = 20;  num_bins_CA3TL_ISI     = 20;
num_bins_CA3MFA    = 20;  num_bins_CA3MFA_ISI    = 20;


%% ---- PSD settings ----
Nslice_psd = 200;
edgesY_psd = linspace(ymin, ymax, Nslice_psd+1);

% ---- Compute PSD for each CA3 neuron type using 10 s window [frlow, frhigh] ----

% CA3PC
mask_pc = (spkTimes_CA3PC >= frlow) & (spkTimes_CA3PC <= frhigh);
[x_psd_PC, fs_psd_PC] = build_global_pop_timeseries( ...
    spkTimes_CA3PC(mask_pc), spkCA3PC_y(mask_pc), edgesY_psd, binMS);
[f_psd_PC, Pxx_psd_PC] = compute_psd(x_psd_PC, fs_psd_PC);

% CA3BC
mask_bc = (spkTimes_CA3BC >= frlow) & (spkTimes_CA3BC <= frhigh);
[x_psd_BC, fs_psd_BC] = build_global_pop_timeseries( ...
    spkTimes_CA3BC(mask_bc), spkCA3BC_y(mask_bc), edgesY_psd, binMS);
[f_psd_BC, Pxx_psd_BC] = compute_psd(x_psd_BC, fs_psd_BC);

% CA3AAC
mask_aac = (spkTimes_CA3AAC >= frlow) & (spkTimes_CA3AAC <= frhigh);
[x_psd_AAC, fs_psd_AAC] = build_global_pop_timeseries( ...
    spkTimes_CA3AAC(mask_aac), spkCA3AAC_y(mask_aac), edgesY_psd, binMS);
[f_psd_AAC, Pxx_psd_AAC] = compute_psd(x_psd_AAC, fs_psd_AAC);

% CA3BCCCK
mask_bccck = (spkTimes_CA3BCCCK >= frlow) & (spkTimes_CA3BCCCK <= frhigh);
[x_psd_BCCCK, fs_psd_BCCCK] = build_global_pop_timeseries( ...
    spkTimes_CA3BCCCK(mask_bccck), spkCA3BCCCK_y(mask_bccck), edgesY_psd, binMS);
[f_psd_BCCCK, Pxx_psd_BCCCK] = compute_psd(x_psd_BCCCK, fs_psd_BCCCK);

% CA3BisC
mask_bisc = (spkTimes_CA3BisC >= frlow) & (spkTimes_CA3BisC <= frhigh);
[x_psd_BisC, fs_psd_BisC] = build_global_pop_timeseries( ...
    spkTimes_CA3BisC(mask_bisc), spkCA3BisC_y(mask_bisc), edgesY_psd, binMS);
[f_psd_BisC, Pxx_psd_BisC] = compute_psd(x_psd_BisC, fs_psd_BisC);

% CA3OLM
mask_olm = (spkTimes_CA3OLM >= frlow) & (spkTimes_CA3OLM <= frhigh);
[x_psd_OLM, fs_psd_OLM] = build_global_pop_timeseries( ...
    spkTimes_CA3OLM(mask_olm), spkCA3OLM_y(mask_olm), edgesY_psd, binMS);
[f_psd_OLM, Pxx_psd_OLM] = compute_psd(x_psd_OLM, fs_psd_OLM);

% CA3TL
mask_tl = (spkTimes_CA3TL >= frlow) & (spkTimes_CA3TL <= frhigh);
[x_psd_TL, fs_psd_TL] = build_global_pop_timeseries( ...
    spkTimes_CA3TL(mask_tl), spkCA3TL_y(mask_tl), edgesY_psd, binMS);
[f_psd_TL, Pxx_psd_TL] = compute_psd(x_psd_TL, fs_psd_TL);

% CA3MFA
mask_mfa = (spkTimes_CA3MFA >= frlow) & (spkTimes_CA3MFA <= frhigh);
[x_psd_MFA, fs_psd_MFA] = build_global_pop_timeseries( ...
    spkTimes_CA3MFA(mask_mfa), spkCA3MFA_y(mask_mfa), edgesY_psd, binMS);
[f_psd_MFA, Pxx_psd_MFA] = compute_psd(x_psd_MFA, fs_psd_MFA);

%% ======================================================================
%  FIGURE 7 - CA3 raster plot only
% ======================================================================

ca3Names = {'PC','AAC','BC','BCCCK','BisC','OLM','TL','MFA'};

ca3SpikeTimes = {spkTimes_CA3PC, spkTimes_CA3AAC, spkTimes_CA3BC, ...
                 spkTimes_CA3BCCCK, spkTimes_CA3BisC, spkTimes_CA3OLM, ...
                 spkTimes_CA3TL, spkTimes_CA3MFA};

ca3SpikeY = {spkCA3PC_y, spkCA3AAC_y, spkCA3BC_y, ...
             spkCA3BCCCK_y, spkCA3BisC_y, spkCA3OLM_y, ...
             spkCA3TL_y, spkCA3MFA_y};

ca3RasterAlpha = [0.25, 0.20, 0.06, 0.5, 0.3, 0.2, 0.03, 0.25];% 0.25 0.2 0.06

% PC occupies four rows; all other CA3 neuron types occupy one row
ca3RasterRows = {[1 2 3 4], 5, 6, 7, 8, 9, 10, 11};

figure(7); clf;
set(gcf, 'Units', 'normalized', 'Position', [0.12, 0.05, 0.55, 0.88]);

for k = 1:numel(ca3Names)
    subplot(11, 1, ca3RasterRows{k});

    scatter(ca3SpikeTimes{k}, ca3SpikeY{k}, sz, 'k', 'filled');% sz
    alpha(ca3RasterAlpha(k));

    xlim([low up]);
    ylim([ymin ymax]);

    ax = gca;
    ax.Box = 'off';
    ax.FontSize = 12;   % x/y tick number size

    yl = ylabel(ca3Names{k});
    yl.FontSize = 14;   % neuron-type label size
    yl.FontWeight = 'normal';
    yl.Color = 'k';

    if k < numel(ca3Names)
        ax.XTick = [];
    else
        xticks(tick_positions);
        xticklabels(tick_labels);
        xlabel('Time (sec)', 'FontSize', 17);
    end
end

%% ======================================================================
%  FIGURE 8 - CA3 statistics only
%  Layout: 8 x 3
%    Col 1 : FR histogram + mean FR value
%    Col 2 : Pairwise CC heatmap
%    Col 3 : PSD
% ======================================================================

ca3FR = {CA3PCFiringRates, CA3AACFiringRates, CA3BCFiringRates, ...
         CA3BCCCKFiringRates, CA3BisCFiringRates, CA3OLMFiringRates, ...
         CA3TLFiringRates, CA3MFAFiringRates};

ca3FRBins = [num_bins_CA3PC, num_bins_CA3AAC, num_bins_CA3BC, ...
             num_bins_CA3BCCCK, num_bins_CA3BisC, num_bins_CA3OLM, ...
             num_bins_CA3TL, num_bins_CA3MFA];

ca3CC = {CC_CA3PC, CC_CA3AAC, CC_CA3BC, CC_CA3BCCCK, ...
         CC_CA3BisC, CC_CA3OLM, CC_CA3TL, CC_CA3MFA};

ca3PsdF = {f_psd_PC, f_psd_AAC, f_psd_BC, f_psd_BCCCK, ...
           f_psd_BisC, f_psd_OLM, f_psd_TL, f_psd_MFA};

ca3PsdP = {Pxx_psd_PC, Pxx_psd_AAC, Pxx_psd_BC, Pxx_psd_BCCCK, ...
           Pxx_psd_BisC, Pxx_psd_OLM, Pxx_psd_TL, Pxx_psd_MFA};

figure(8); clf;
set(gcf, 'Units', 'normalized', 'Position', [0.02, 0.05, 0.82, 0.88]);

for k = 1:numel(ca3Names)
    frIdx  = (k - 1) * 3 + 1;
    ccIdx  = (k - 1) * 3 + 2;
    psdIdx = (k - 1) * 3 + 3;

    %% -------------------- FR histogram --------------------
    subplot(8, 3, frIdx);

    data = ca3FR{k};
    data = data(isfinite(data));

    if isempty(data)
        meanFR = NaN;
        xlim([0 1]);
        ylim([0 1]);
    else
        histogram(data, ca3FRBins(k), ...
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

    text(-0.08, 0.5, ca3Names{k}, ...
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

    if k == numel(ca3Names)
        text(0.5, -0.35, 'FR (Hz)', ...
            'Units', 'normalized', ...
            'HorizontalAlignment', 'center', ...
            'VerticalAlignment', 'top', ...
            'FontSize', 15, ...
            'Color', 'k', ...
            'Clipping', 'off');
    end
    %% CA3 PC FR decrease to 1.22Hz instead of >2.0Hz; BisC increase to 12Hz instead of 10 (legend)

    %% -------------------- Pairwise CC --------------------
    subplot(8, 3, ccIdx);

    imagesc(lagAxis, distAxis, abs(ca3CC{k}));
    axis xy;
    caxis(climAbs);
    xlim([-1500 1500]);
    ylim([-5 5]);% ylim([-3 3]);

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

    if k == numel(ca3Names)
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

    validIdx = ca3PsdF{k} > 0 & ca3PsdP{k} > 0;

    loglog(ca3PsdF{k}(validIdx), ca3PsdP{k}(validIdx), ...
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

    if k == numel(ca3Names)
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