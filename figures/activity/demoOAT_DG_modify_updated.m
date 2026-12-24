
clear
clc
clear
close all
initOAT;

%% Define necessary variables for generationg plot and histogram
alp = 0.28;% 0.35

low = 10000;up = 13000; % in ms 20000 to 21000
tickStep = 1000;  % 1 seconds in ms
myTicks = low : tickStep : up;
myTickLabels_s = myTicks / 1000;% in second

% 20 sec
sz = 3;num_bins = 20;% for histogram
title_size = 17.0;%


%% Calculate tick positions and labels based on 'low' and 'up'
num_ticks = 6; % You can change this to increase/decrease the number of ticks
tick_positions = linspace(low, up, num_ticks);
tick_labels = arrayfun(@num2str, linspace(low/1000, up/1000, num_ticks), 'UniformOutput', false);

%% read neuron index location
% User need to include 'locs_.dat' within '.../scripts'
locsMEC = 'locs_MEC.dat'; locsLEC = 'locs_LEC.dat';
locsDGGC = 'locs_DGGC.dat';% locs_DGGC(9IN 66000MEC).dat

locsDGMC = 'locs_DGMC.dat';
locsDGBC = 'locs_DGBC.dat';locsDGAAC = 'locs_DGAAC.dat';
locsDGBCCCK = 'locs_DGBCCCK.dat';locsDGHICAP = 'locs_DGHICAP.dat';
locsDGHIPP = 'locs_DGHIPP.dat';locsDGMOPP = 'locs_DGMOPP.dat';
locsDGTML = 'locs_DGTML.dat';


%% Read Simulated Data
SR_MEC = SpikeReader('../results/spk_EC_MEC.dat');
spkData_MEC = SR_MEC.readSpikes(-1);
[locs_x_MEC,locs_y_MEC,spkMEC_x,spkMEC_y,spkTimes_MEC] = ...
    AccessLocationData(locsMEC,spkData_MEC);

SR_LEC = SpikeReader('../results/spk_EC_LEC.dat');
spkData_LEC = SR_LEC.readSpikes(-1);
[locs_x_LEC,locs_y_LEC,spkLEC_x,spkLEC_y,spkTimes_LEC] = ...
    AccessLocationData(locsLEC,spkData_LEC);

SR_DGGC = SpikeReader('../results/spk_DG_GC_1200sec.dat');
spkData_DGGC = SR_DGGC.readSpikes(-1); % binWindowMs
[locs_x_DGGC,locs_y_DGGC,spkDGGC_x,spkDGGC_y,spkTimes_DGGC] = ...
    AccessLocationData(locsDGGC,spkData_DGGC);

SR_DGBC = SpikeReader('../results/spk_DG_BC.dat');
spkData_DGBC = SR_DGBC.readSpikes(-1);
[locs_x_DGBC,locs_y_DGBC,spkDGBC_x,spkDGBC_y,spkTimes_DGBC] = ...
    AccessLocationData(locsDGBC,spkData_DGBC);

SR_DGAAC = SpikeReader('../results/spk_DG_AAC.dat');
spkData_DGAAC = SR_DGAAC.readSpikes(-1);
[locs_x_DGAAC,locs_y_DGAAC,spkDGAAC_x,spkDGAAC_y,spkTimes_DGAAC] = ...
    AccessLocationData(locsDGAAC,spkData_DGAAC);

SR_DGBCCCK = SpikeReader('../results/spk_DG_BCCCK.dat');
spkData_DGBCCCK = SR_DGBCCCK.readSpikes(-1);
[locs_x_DGBCCCK,locs_y_DGBCCCK,spkDGBCCCK_x,spkDGBCCCK_y,spkTimes_DGBCCCK] = ...
    AccessLocationData(locsDGBCCCK,spkData_DGBCCCK);

SR_DGHICAP = SpikeReader('../results/spk_DG_HICAP.dat');
spkData_DGHICAP = SR_DGHICAP.readSpikes(-1);
[locs_x_DGHICAP,locs_y_DGHICAP,spkDGHICAP_x,spkDGHICAP_y,spkTimes_DGHICAP] = ...
    AccessLocationData(locsDGHICAP,spkData_DGHICAP);

SR_DGHIPP = SpikeReader('../results/spk_DG_HIPP.dat');
spkData_DGHIPP = SR_DGHIPP.readSpikes(-1);
[locs_x_DGHIPP,locs_y_DGHIPP,spkDGHIPP_x,spkDGHIPP_y,spkTimes_DGHIPP] = ...
    AccessLocationData(locsDGHIPP,spkData_DGHIPP);

SR_DGMOPP = SpikeReader('../results/spk_DG_MOPP.dat');
spkData_DGMOPP = SR_DGMOPP.readSpikes(-1);
[locs_x_DGMOPP,locs_y_DGMOPP,spkDGMOPP_x,spkDGMOPP_y,spkTimes_DGMOPP] = ...
    AccessLocationData(locsDGMOPP,spkData_DGMOPP);

SR_DGTML = SpikeReader('../results/spk_DG_TML.dat');
spkData_DGTML = SR_DGTML.readSpikes(-1);
[locs_x_DGTML,locs_y_DGTML,spkDGTML_x,spkDGTML_y,spkTimes_DGTML] = ...
    AccessLocationData(locsDGTML,spkData_DGTML);

SR_DGMC = SpikeReader('../results/spk_DG_MC.dat');
spkData_DGMC = SR_DGMC.readSpikes(-1);
[locs_x_DGMC,locs_y_DGMC,spkDGMC_x,spkDGMC_y,spkTimes_DGMC] = ...
    AccessLocationData(locsDGMC,spkData_DGMC);


%% Save DGGC for correlation analysis

% random-looking window
mask_random = spkTimes_DGGC>=140000 & spkTimes_DGGC<=141000;
spkTimes_rand = spkTimes_DGGC(mask_random);
spkY_rand     = spkDGGC_y(mask_random);
save('spkDGGC_random.mat','spkTimes_rand','spkY_rand');

% synchronized-looking window
mask_syn = spkTimes_DGGC>=low & spkTimes_DGGC<=up;
spkTimes_syn = spkTimes_DGGC(mask_syn);
spkY_syn     = spkDGGC_y(mask_syn);
save('spkDGGC_syn.mat','spkTimes_syn','spkY_syn');

%% Check DGGC current and voltage
% nR_DGGC = NeuronReader('../results/n_DG_GC.dat');
% Values_DGGC = nR_DGGC.readValues;
% voltage_DGGC = Values_DGGC.v;
% current_DGGC = Values_DGGC.I;
% recovery_DGGC = Values_DGGC.u;


%% raster plot only
fig5 = figure(5); 
subplot(10,1,[1,2])
scatter(spkTimes_DGGC,spkDGGC_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
title('GC','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

subplot(10,1,4)
scatter(spkTimes_DGBC,spkDGBC_y,2,'k','filled');
% ylabel('Dorso-Ventral(mm)');
alpha(0.35);
title('BC','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

subplot(10,1,5)
scatter(spkTimes_DGAAC,spkDGAAC_y, sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
title('AAC','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

subplot(10,1,6)
scatter(spkTimes_DGBCCCK,spkDGBCCCK_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
title('BCCCK','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

subplot(10,1,7)
scatter(spkTimes_DGHICAP,spkDGHICAP_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
title('HICAP','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

subplot(10,1,8)
scatter(spkTimes_DGHIPP,spkDGHIPP_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
title('HIPP','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

subplot(10,1,9)
scatter(spkTimes_DGMOPP,spkDGMOPP_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
title('MOPP','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

subplot(10,1,10)
scatter(spkTimes_DGTML,spkDGTML_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
title('TML','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
xticks(tick_positions);
xticklabels(tick_labels);
xlabel('Time(sec)');

subplot(10,1,3)
scatter(spkTimes_DGMC,spkDGMC_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
title('MC','FontSize',title_size);
% xlim([0,60000]);
xlim([low,up]);
set(gca,'xtick',[]);

% % ------------------------------------------------------
%% Plot real data
% % ------------------------------------------------------
% % Data is from another directory, so using the full path
spkDG_real = readtable('~/CARLsim/projects/grid_cells/File1-spikes(20150320 - CA3 only).xlsx');
channels = spkDG_real.Channel;  % Channel column
units = spkDG_real.Unit;        % Unit column
DGtimestamps = spkDG_real.Timestamp;  % Timestamp column
DGtimestamps = DGtimestamps*1000;% covert to ms

% Generate unique neuron indices based on Channel and Unit
[~, ~, DGneuron_indices] = unique([channels units], 'rows');

% Create the 2-row matrix
DG_realdata = [DGtimestamps'; DGneuron_indices'];
num_DGneurons = max(DGneuron_indices);

%% Compare real and simulated data

% num_simDGGC = max(spkData_DGGC(2, :)); % Number of neurons in simulated data
% 
% % Randomly sample a subset of simulated neurons
% random_seed = 242; % Modify this as needed
% rng(random_seed);
% num_random_samples = 10; % Placeholder for future use
% 
% num_sample_neurons = min(num_DGneurons, num_simDGGC); % Match the real data neuron count
% sampled_neurons = randperm(num_simDGGC, num_sample_neurons);
% 
% % Filter the simulated data for the sampled neurons
% sampled_sim_indices = ismember(spkData_DGGC(2, :), sampled_neurons);
% sampled_spkData_DGGC = spkData_DGGC(:, sampled_sim_indices); % Filtered simulated data
% sampled_spkTimes_DGGC = spkTimes_DGGC(sampled_sim_indices);  % Corresponding spike times
% sampled_spkDGGC_y = spkDGGC_y(sampled_neurons);              % Corresponding neuron locations
% 
% % Compare spike rates (real vs. simulated)
% real_firing_rates = histcounts(DG_realdata(2, :), 1:num_DGneurons+1) / (max(DGtimestamps) / 1000); % Spikes per second
% sim_firing_rates = histcounts(sampled_spkData_DGGC(2, :), 1:num_sample_neurons+1) / (max(sampled_spkData_DGGC(1, :)) / 1000); % Spikes per second

% fig4 = figure(4); 
% subplot(2,2,1);
% scatter(DG_realdata(1, :), DG_realdata(2, :), 10, 'r', 'filled', 'MarkerFaceAlpha', 0.3); % Real data
% xlabel('Time (ms)');
% ylabel('Neuron Index');
% title('Raster Plot (Real Data)');
% xlim([min(DGtimestamps), max(DGtimestamps)]);
% ylim([0, num_DGneurons + 1]);
% set(gca, 'YDir', 'reverse'); % Flip Y-axis for raster plot style
% 
% subplot(2,2,2);
% scatter(1:num_DGneurons, real_firing_rates, 15, 'r', 'filled'); hold on;
% scatter(1:num_sample_neurons, sim_firing_rates, 15, 'b', 'filled');
% xlabel('Neuron Index');
% ylabel('Firing Rate (Hz)');
% legend('Real Data', 'Simulated Data');
% title('Firing Rate Comparison');
% grid on;
% 
% subplot(2,2,3);
% scatter(sampled_spkData_DGGC(1, :), sampled_spkData_DGGC(2, :), 10, 'b', 'filled', 'MarkerFaceAlpha', 0.3); % Simulated data
% xlabel('Time (ms)');
% ylabel('Neuron Index');
% title('Raster Plot (Simulated Data)');
% xlim([min(sampled_spkData_DGGC(1, :)), max(sampled_spkData_DGGC(1, :))]);
% ylim([0, num_sample_neurons + 1]);
% set(gca, 'YDir', 'reverse'); % Flip Y-axis for raster plot style
% 
% subplot(2,2,4);
% scatter(1:num_DGneurons, real_firing_rates, 15, 'r', 'filled'); hold on;
% scatter(1:num_sample_neurons, sim_firing_rates, 15, 'b', 'filled');
% xlabel('Neuron Index');
% ylabel('Firing Rate (Hz)');
% legend('Real Data', 'Simulated Data');
% title('Firing Rate Comparison');
% % ------------------------------------------------------
%% Plot real data end


%% Calculate firing rate and ISI in 3 sec windows, same as raster plot length
% MECFiringRates = calculateFiringRates(spkData_MEC, low, up);
% MECISIs        = calculateISIs(spkData_MEC, low, up);
% 
% LECFiringRates = calculateFiringRates(spkData_LEC, low, up);
% LECISIs        = calculateISIs(spkData_LEC, low, up);
% 
% DGGCFiringRates = calculateFiringRates(spkData_DGGC, low, up);
% DGGCISIs        = calculateISIs(spkData_DGGC, low, up);
% 
% DGMCFiringRates = calculateFiringRates(spkData_DGMC, low, up);
% DGMCISIs        = calculateISIs(spkData_DGMC, low, up);
% 
% DGBCFiringRates = calculateFiringRates(spkData_DGBC, low, up);
% DGBCISIs        = calculateISIs(spkData_DGBC, low, up);
% 
% DGAACFiringRates = calculateFiringRates(spkData_DGAAC, low, up);
% DGAACISIs        = calculateISIs(spkData_DGAAC, low, up);
% 
% DGBCCCKFiringRates = calculateFiringRates(spkData_DGBCCCK, low, up);
% DGBCCCKISIs        = calculateISIs(spkData_DGBCCCK, low, up);
% 
% DGHICAPFiringRates = calculateFiringRates(spkData_DGHICAP, low, up);
% DGHICAPISIs        = calculateISIs(spkData_DGHICAP, low, up);
% 
% DGHIPPFiringRates = calculateFiringRates(spkData_DGHIPP, low, up);
% DGHIPPISIs        = calculateISIs(spkData_DGHIPP, low, up);
% 
% DGMOPPFiringRates = calculateFiringRates(spkData_DGMOPP, low, up);
% DGMOPPISIs        = calculateISIs(spkData_DGMOPP, low, up);
% 
% DGTMLFiringRates = calculateFiringRates(spkData_DGTML, low, up);
% DGTMLISIs        = calculateISIs(spkData_DGTML, low, up);

%% Calculate firing rate and ISI in 10 sec windows
frlow = 10000;
frhigh  = 20000;   % 10 s window

% MECFiringRates   = calculateFiringRates(spkData_MEC,    frlow, frhigh);
% MECISIs          = calculateISIs(spkData_MEC,           frlow, frhigh);
% 
% LECFiringRates   = calculateFiringRates(spkData_LEC,    frlow, frhigh);
% LECISIs          = calculateISIs(spkData_LEC,           frlow, frhigh);

DGGCFiringRates  = calculateFiringRates(spkData_DGGC,   frlow, frhigh);
DGGCISIs         = calculateISIs(spkData_DGGC,          frlow, frhigh);

DGMCFiringRates  = calculateFiringRates(spkData_DGMC,   frlow, frhigh);
DGMCISIs         = calculateISIs(spkData_DGMC,          frlow, frhigh);

DGBCFiringRates  = calculateFiringRates(spkData_DGBC,   frlow, frhigh);
DGBCISIs         = calculateISIs(spkData_DGBC,          frlow, frhigh);

DGAACFiringRates = calculateFiringRates(spkData_DGAAC,  frlow, frhigh);
DGAACISIs        = calculateISIs(spkData_DGAAC,         frlow, frhigh);

DGBCCCKFiringRates = calculateFiringRates(spkData_DGBCCCK, frlow, frhigh);
DGBCCCKISIs        = calculateISIs(spkData_DGBCCCK,        frlow, frhigh);

DGHICAPFiringRates = calculateFiringRates(spkData_DGHICAP, frlow, frhigh);
DGHICAPISIs        = calculateISIs(spkData_DGHICAP,        frlow, frhigh);

DGHIPPFiringRates  = calculateFiringRates(spkData_DGHIPP,  frlow, frhigh);
DGHIPPISIs         = calculateISIs(spkData_DGHIPP,         frlow, frhigh);

DGMOPPFiringRates  = calculateFiringRates(spkData_DGMOPP,  frlow, frhigh);
DGMOPPISIs         = calculateISIs(spkData_DGMOPP,         frlow, frhigh);

DGTMLFiringRates   = calculateFiringRates(spkData_DGTML,   frlow, frhigh);
DGTMLISIs          = calculateISIs(spkData_DGTML,          frlow, frhigh);


%% Calculate cross correlation and PSD
binMS = 5; % 5ms, match with C++

% ---------------- Cross-correlation settings ----------------
sres   = 0.05;     % mm
twidth = 1500;     % ms (half-width)
ymin     = 0; 
ymax = 10;
maxDist = ymax;    % mm (match your earlier usage)
ratio = 20;  % 20; Do downsample only for calculating CC

% ---------------- 1) Compute CC maps ----------------

% DGGC (downsample for CC)
[~, ~, ~, spkDGGC_y_d, spkTimes_DGGC_d] = DownSample(locsDGGC, spkData_DGGC, ratio);
[CC_DGGC, distAxis, lagAxis] = autocorr2d_pairwise(spkTimes_DGGC_d, spkDGGC_y_d, low, up, binMS, sres, ymin, ymax, maxDist, twidth);

% Others (NO downsample for CC)
[CC_DGMC,  ~, ~] = autocorr2d_pairwise(spkTimes_DGMC,  spkDGMC_y,  low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_DGBC,  ~, ~] = autocorr2d_pairwise(spkTimes_DGBC,  spkDGBC_y,  low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_DGAAC, ~, ~] = autocorr2d_pairwise(spkTimes_DGAAC, spkDGAAC_y, low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_DGBCCCK,~,~] = autocorr2d_pairwise(spkTimes_DGBCCCK, spkDGBCCCK_y, low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_DGHICAP,~,~] = autocorr2d_pairwise(spkTimes_DGHICAP, spkDGHICAP_y, low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_DGHIPP, ~, ~] = autocorr2d_pairwise(spkTimes_DGHIPP,  spkDGHIPP_y,  low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_DGMOPP, ~, ~] = autocorr2d_pairwise(spkTimes_DGMOPP,  spkDGMOPP_y,  low, up, binMS, sres, ymin, ymax, maxDist, twidth);
[CC_DGTML,  ~, ~] = autocorr2d_pairwise(spkTimes_DGTML,   spkDGTML_y,   low, up, binMS, sres, ymin, ymax, maxDist, twidth);

% Shared clim for abs(CC) heatmaps (robust)
allAbs = [abs(CC_DGGC(:)); abs(CC_DGMC(:)); abs(CC_DGBC(:)); abs(CC_DGAAC(:)); ...
          abs(CC_DGBCCCK(:)); abs(CC_DGHICAP(:)); abs(CC_DGHIPP(:)); abs(CC_DGMOPP(:)); abs(CC_DGTML(:))];
allAbs = allAbs(isfinite(allAbs));
cAbs = prctile(allAbs, 99);
if isempty(cAbs) || ~isfinite(cAbs) || cAbs <= 0, cAbs = 1e-3; end
climAbs = [0 cAbs];


%% ---- define histogram bins per neuron (easy to adjust) ----
num_bins_GC     = 20;num_bins_GC_ISI = 20;
num_bins_MC     = 20;num_bins_MC_ISI = 20;
num_bins_BC     = 20;num_bins_BC_ISI = 20;
num_bins_AAC     = 20;num_bins_AAC_ISI = 20;
num_bins_BCCCK     = 20;num_bins_BCCCK_ISI = 20;
num_bins_HICAP     = 20;num_bins_HICAP_ISI = 20;
num_bins_HIPP     = 20;num_bins_HIPP_ISI = 20;
num_bins_MOPP     = 20;num_bins_MOPP_ISI = 20;
num_bins_TML     = 20;num_bins_TML_ISI = 20;

%% ---- PSD settings (same as CorrPSD_DGCA3.m) ----
Nslice_psd = 200;% 200
edgesY_psd = linspace(ymin, ymax, Nslice_psd+1);
 
% ---- Compute PSD for each neuron type using 10 s window [frlow, frhigh] ----
% DGGC: NO downsample for PSD
mask_dggc = (spkTimes_DGGC >= frlow) & (spkTimes_DGGC <= frhigh);
[x_psd_DGGC, fs_psd_DGGC] = build_global_pop_timeseries( ...
    spkTimes_DGGC(mask_dggc), spkDGGC_y(mask_dggc), edgesY_psd, binMS);
[f_psd_DGGC, Pxx_psd_DGGC] = compute_psd(x_psd_DGGC, fs_psd_DGGC);

% DGMC
mask_mc = (spkTimes_DGMC >= frlow) & (spkTimes_DGMC <= frhigh);
[x_psd_MC, fs_psd_MC] = build_global_pop_timeseries( ...
    spkTimes_DGMC(mask_mc), spkDGMC_y(mask_mc), edgesY_psd, binMS);
[f_psd_MC, Pxx_psd_MC] = compute_psd(x_psd_MC, fs_psd_MC);

% DGBC
mask_bc = (spkTimes_DGBC >= frlow) & (spkTimes_DGBC <= frhigh);
[x_psd_BC, fs_psd_BC] = build_global_pop_timeseries( ...
    spkTimes_DGBC(mask_bc), spkDGBC_y(mask_bc), edgesY_psd, binMS);
[f_psd_BC, Pxx_psd_BC] = compute_psd(x_psd_BC, fs_psd_BC);

% DGAAC
mask_aac = (spkTimes_DGAAC >= frlow) & (spkTimes_DGAAC <= frhigh);
[x_psd_AAC, fs_psd_AAC] = build_global_pop_timeseries( ...
    spkTimes_DGAAC(mask_aac), spkDGAAC_y(mask_aac), edgesY_psd, binMS);
[f_psd_AAC, Pxx_psd_AAC] = compute_psd(x_psd_AAC, fs_psd_AAC);

% DGBCCCK
mask_bccck = (spkTimes_DGBCCCK >= frlow) & (spkTimes_DGBCCCK <= frhigh);
[x_psd_BCCCK, fs_psd_BCCCK] = build_global_pop_timeseries( ...
    spkTimes_DGBCCCK(mask_bccck), spkDGBCCCK_y(mask_bccck), edgesY_psd, binMS);
[f_psd_BCCCK, Pxx_psd_BCCCK] = compute_psd(x_psd_BCCCK, fs_psd_BCCCK);

% DGHICAP
mask_hicap = (spkTimes_DGHICAP >= frlow) & (spkTimes_DGHICAP <= frhigh);
[x_psd_HICAP, fs_psd_HICAP] = build_global_pop_timeseries( ...
    spkTimes_DGHICAP(mask_hicap), spkDGHICAP_y(mask_hicap), edgesY_psd, binMS);
[f_psd_HICAP, Pxx_psd_HICAP] = compute_psd(x_psd_HICAP, fs_psd_HICAP);

% DGHIPP
mask_hipp = (spkTimes_DGHIPP >= frlow) & (spkTimes_DGHIPP <= frhigh);
[x_psd_HIPP, fs_psd_HIPP] = build_global_pop_timeseries( ...
    spkTimes_DGHIPP(mask_hipp), spkDGHIPP_y(mask_hipp), edgesY_psd, binMS);
[f_psd_HIPP, Pxx_psd_HIPP] = compute_psd(x_psd_HIPP, fs_psd_HIPP);

% DGMOPP
mask_mopp = (spkTimes_DGMOPP >= frlow) & (spkTimes_DGMOPP <= frhigh);
[x_psd_MOPP, fs_psd_MOPP] = build_global_pop_timeseries( ...
    spkTimes_DGMOPP(mask_mopp), spkDGMOPP_y(mask_mopp), edgesY_psd, binMS);
[f_psd_MOPP, Pxx_psd_MOPP] = compute_psd(x_psd_MOPP, fs_psd_MOPP);

% DGTML
mask_tml = (spkTimes_DGTML >= frlow) & (spkTimes_DGTML <= frhigh);
[x_psd_TML, fs_psd_TML] = build_global_pop_timeseries( ...
    spkTimes_DGTML(mask_tml), spkDGTML_y(mask_tml), edgesY_psd, binMS);
[f_psd_TML, Pxx_psd_TML] = compute_psd(x_psd_TML, fs_psd_TML);


%% ======================================================================
%  FIGURE 7 - DG raster plot only
% ======================================================================

dgNames = {'GC','MC','AAC','BC','BCCCK','HICAP','HIPP','MOPP','TML'};
dgSpikeTimes = {spkTimes_DGGC, spkTimes_DGMC, spkTimes_DGAAC, spkTimes_DGBC, ...
                spkTimes_DGBCCCK, spkTimes_DGHICAP, spkTimes_DGHIPP, ...
                spkTimes_DGMOPP, spkTimes_DGTML};
dgSpikeY = {spkDGGC_y, spkDGMC_y, spkDGAAC_y, spkDGBC_y, ...
            spkDGBCCCK_y, spkDGHICAP_y, spkDGHIPP_y, ...
            spkDGMOPP_y, spkDGTML_y};

dgRasterAlpha = [0.25, 0.25, 0.20, 0.08, 0.90, 0.50, 0.10, 0.90, 0.05];%1/10
% dgRasterAlpha = [0.65, 0.65, 0.60, 0.68, 0.90, 0.60, 0.10, 0.90, 0.8];%1/500
% GC occupies four rows; all other DG neuron types occupy one row
dgRasterRows = {[1 2 3 4], 5, 6, 7, 8, 9, 10, 11, 12};

figure(7); clf;
set(gcf, 'Units', 'normalized', 'Position', [0.12, 0.05, 0.55, 0.88]);

for k = 1:numel(dgNames)
    subplot(12, 1, dgRasterRows{k});

    scatter(dgSpikeTimes{k}, dgSpikeY{k}, sz, 'k', 'filled');
    alpha(dgRasterAlpha(k));

    xlim([low up]);
    ylim([ymin ymax]);

    ax = gca;
    ax.Box = 'off';
    ax.FontSize = 12;   % x/y tick number size

    yl = ylabel(dgNames{k});
    yl.FontSize = 14;   % neuron-type label size
    yl.FontWeight = 'normal';
    yl.Color = 'k';

    if k < numel(dgNames)
        ax.XTick = [];
    else
        xticks(tick_positions);
        xticklabels(tick_labels);
        xlabel('Time (sec)', 'FontSize', 18);
    end
end

%% ======================================================================
%  FIGURE 8 - DG statistics only
%  Layout: 9 x 3
%    Col 1 : FR histogram + mean FR value
%    Col 2 : Pairwise CC heatmap
%    Col 3 : PSD
% ======================================================================

dgFR = {DGGCFiringRates, DGMCFiringRates, DGAACFiringRates, DGBCFiringRates, ...
        DGBCCCKFiringRates, DGHICAPFiringRates, DGHIPPFiringRates, ...
        DGMOPPFiringRates, DGTMLFiringRates};

dgFRBins = [num_bins_GC, num_bins_MC, num_bins_AAC, num_bins_BC, ...
            num_bins_BCCCK, num_bins_HICAP, num_bins_HIPP, num_bins_MOPP, num_bins_TML];

dgCC = {CC_DGGC, CC_DGMC, CC_DGAAC, CC_DGBC, CC_DGBCCCK, ...
        CC_DGHICAP, CC_DGHIPP, CC_DGMOPP, CC_DGTML};

dgPsdF = {f_psd_DGGC, f_psd_MC, f_psd_AAC, f_psd_BC, f_psd_BCCCK, ...
          f_psd_HICAP, f_psd_HIPP, f_psd_MOPP, f_psd_TML};

dgPsdP = {Pxx_psd_DGGC, Pxx_psd_MC, Pxx_psd_AAC, Pxx_psd_BC, Pxx_psd_BCCCK, ...
          Pxx_psd_HICAP, Pxx_psd_HIPP, Pxx_psd_MOPP, Pxx_psd_TML};

figure(8); clf;
set(gcf, 'Units', 'normalized', 'Position', [0.02, 0.05, 0.82, 0.88]);

for k = 1:numel(dgNames)
    frIdx  = (k - 1) * 3 + 1;
    ccIdx  = (k - 1) * 3 + 2;
    psdIdx = (k - 1) * 3 + 3;

    %% -------------------- FR histogram --------------------
    subplot(9, 3, frIdx);

    data = dgFR{k};
    data = data(isfinite(data));

    if isempty(data)
        meanFR = NaN;
        xlim([0 1]);
        ylim([0 1]);
    else
        histogram(data, dgFRBins(k), ...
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

    % fixed neuron type label; moved right compared with previous version
    text(-0.08, 0.5, dgNames{k}, ...
        'Units', 'normalized', ...
        'Rotation', 90, ...
        'HorizontalAlignment', 'center', ...
        'VerticalAlignment', 'middle', ...
        'FontSize', title_size, ...
        'Color', 'k', ...
        'Clipping', 'off');

    % FR value only; moved left so it stays inside the subplot
    text(0.88, 0.85, sprintf('%.2f', meanFR), ...
        'Units', 'normalized', ...
        'HorizontalAlignment', 'right', ...
        'VerticalAlignment', 'top', ...
        'FontSize', title_size, ...
        'Color', 'k', ...
        'Clipping', 'off');

    % no FR x tick values; keep only FR label
    if k == numel(dgNames)
        text(0.5, -0.35, 'FR (Hz)', ...
            'Units', 'normalized', ...
            'HorizontalAlignment', 'center', ...
            'VerticalAlignment', 'top', ...
            'FontSize', 15, ...
            'Color', 'k', ...
            'Clipping', 'off');
    end

    %% -------------------- Pairwise CC --------------------
    subplot(9, 3, ccIdx);

    imagesc(lagAxis, distAxis, abs(dgCC{k}));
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

    if k == numel(dgNames)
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
    subplot(9, 3, psdIdx);

    validIdx = dgPsdF{k} > 0 & dgPsdP{k} > 0;

    loglog(dgPsdF{k}(validIdx), dgPsdP{k}(validIdx), ...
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

    if k == numel(dgNames)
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


