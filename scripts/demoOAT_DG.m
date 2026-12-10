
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
title_size = 8.0;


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

SR_DGGC = SpikeReader('../results/spk_DG_GC.dat');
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

num_simDGGC = max(spkData_DGGC(2, :)); % Number of neurons in simulated data

% Randomly sample a subset of simulated neurons
random_seed = 242; % Modify this as needed
rng(random_seed);
num_random_samples = 10; % Placeholder for future use

num_sample_neurons = min(num_DGneurons, num_simDGGC); % Match the real data neuron count
sampled_neurons = randperm(num_simDGGC, num_sample_neurons);

% Filter the simulated data for the sampled neurons
sampled_sim_indices = ismember(spkData_DGGC(2, :), sampled_neurons);
sampled_spkData_DGGC = spkData_DGGC(:, sampled_sim_indices); % Filtered simulated data
sampled_spkTimes_DGGC = spkTimes_DGGC(sampled_sim_indices);  % Corresponding spike times
sampled_spkDGGC_y = spkDGGC_y(sampled_neurons);              % Corresponding neuron locations

% Compare spike rates (real vs. simulated)
real_firing_rates = histcounts(DG_realdata(2, :), 1:num_DGneurons+1) / (max(DGtimestamps) / 1000); % Spikes per second
sim_firing_rates = histcounts(sampled_spkData_DGGC(2, :), 1:num_sample_neurons+1) / (max(sampled_spkData_DGGC(1, :)) / 1000); % Spikes per second

fig4 = figure(4); 
subplot(2,2,1);
scatter(DG_realdata(1, :), DG_realdata(2, :), 10, 'r', 'filled', 'MarkerFaceAlpha', 0.3); % Real data
xlabel('Time (ms)');
ylabel('Neuron Index');
title('Raster Plot (Real Data)');
xlim([min(DGtimestamps), max(DGtimestamps)]);
ylim([0, num_DGneurons + 1]);
set(gca, 'YDir', 'reverse'); % Flip Y-axis for raster plot style

subplot(2,2,2);
scatter(1:num_DGneurons, real_firing_rates, 15, 'r', 'filled'); hold on;
scatter(1:num_sample_neurons, sim_firing_rates, 15, 'b', 'filled');
xlabel('Neuron Index');
ylabel('Firing Rate (Hz)');
legend('Real Data', 'Simulated Data');
title('Firing Rate Comparison');
grid on;

subplot(2,2,3);
scatter(sampled_spkData_DGGC(1, :), sampled_spkData_DGGC(2, :), 10, 'b', 'filled', 'MarkerFaceAlpha', 0.3); % Simulated data
xlabel('Time (ms)');
ylabel('Neuron Index');
title('Raster Plot (Simulated Data)');
xlim([min(sampled_spkData_DGGC(1, :)), max(sampled_spkData_DGGC(1, :))]);
ylim([0, num_sample_neurons + 1]);
set(gca, 'YDir', 'reverse'); % Flip Y-axis for raster plot style

subplot(2,2,4);
scatter(1:num_DGneurons, real_firing_rates, 15, 'r', 'filled'); hold on;
scatter(1:num_sample_neurons, sim_firing_rates, 15, 'b', 'filled');
xlabel('Neuron Index');
ylabel('Firing Rate (Hz)');
legend('Real Data', 'Simulated Data');
title('Firing Rate Comparison');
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
ratio = 20;  % Do downsample only for calculating CC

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
Nslice_psd = 200;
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
%  FIGURE 7 – same as figure 6 but with a PSD column (col 9) added
%  Layout: 10 x 10
%    Col 1-5 : Raster
%    Col 6   : FR histogram
%    Col 7   : ISI histogram
%    Col 8   : Pairwise CC heatmap (abs)
%    Col 9   : PSD (semilogx, Welch)
%    Col 10  : (reserved for colorbar on last row)
% ======================================================================
% ---- Create figure 7: 10 x 10 grid ----
figure(7); clf;
set(gcf, 'Units', 'normalized', 'Position', [0.02, 0.05, 0.96, 0.88]);
 
% -------------------- DGGC (rows 1-2) --------------------
% Raster (cols 1-5, rows 1-2)
subplot(10,10,[1 2 3 4 5 11 12 13 14 15]);
scatter(spkTimes_DGGC, spkDGGC_y, sz, 'k', 'filled'); alpha(0.25);
ylabel('GC', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca, 'XTick', []);
 
% FR (row 2, col 6)
subplot(10,10,16);
data = DGGCFiringRates(isfinite(DGGCFiringRates));

h = histogram(data, num_bins_GC); 
E = h.BinEdges; V = h.Values; delete(h);
hold on;
x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
title('FR', 'FontSize', title_size);
 
% ISI (row 2, col 7)
subplot(10,10,17);
data = DGGCISIs(isfinite(DGGCISIs));
h = histogram(data, num_bins_GC_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on;
x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
title('ISI', 'FontSize', title_size);
 
% CC (row 2, col 8)
subplot(10,10,18);
imagesc(lagAxis, distAxis, abs(CC_DGGC)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);
title('Pairwise CC', 'FontSize', title_size);
 
% PSD (row 2, col 9)
subplot(10,10,19);
% semilogx(f_psd_DGGC, Pxx_psd_DGGC, 'k', 'LineWidth', 1.2);
plot(f_psd_DGGC, Pxx_psd_DGGC, 'k', 'LineWidth', 1.0);
xlim([0.097, 60]);
title('PSD', 'FontSize', title_size);
box on;
set(gca,'XTick',[]);
 
% -------------------- Row 3: DGMC --------------------
subplot(10,10,[21 22 23 24 25]);
scatter(spkTimes_DGMC, spkDGMC_y, sz, 'k', 'filled'); alpha(0.25);
ylabel('MC', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca,'XTick',[]);
 
subplot(10,10,26);
data = DGMCFiringRates(isfinite(DGMCFiringRates));
h = histogram(data, num_bins_MC); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
 
subplot(10,10,27);
data = DGMCISIs(isfinite(DGMCISIs));
h = histogram(data, num_bins_MC_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
 
subplot(10,10,28);
imagesc(lagAxis, distAxis, abs(CC_DGMC)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);
 
subplot(10,10,29);
% semilogx(f_psd_MC, Pxx_psd_MC, 'k', 'LineWidth', 1.2);
plot(f_psd_MC, Pxx_psd_MC, 'k', 'LineWidth', 1.0);
xlim([0.097, 60]); 
set(gca,'XTick',[]);
box on;
 
% -------------------- Row 4: DGAAC --------------------
subplot(10,10,[31 32 33 34 35]);
scatter(spkTimes_DGAAC, spkDGAAC_y, sz, 'k', 'filled'); alpha(0.2);
ylabel('AAC', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca,'XTick',[]);
 
subplot(10,10,36);
data = DGAACFiringRates(isfinite(DGAACFiringRates));
h = histogram(data, num_bins_AAC); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
 
subplot(10,10,37);
data = DGAACISIs(isfinite(DGAACISIs));
h = histogram(data, num_bins_AAC_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
 
subplot(10,10,38);
imagesc(lagAxis, distAxis, abs(CC_DGAAC)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);
 
subplot(10,10,39);
% semilogx(f_psd_AAC, Pxx_psd_AAC, 'k', 'LineWidth', 1.2);
plot(f_psd_AAC, Pxx_psd_AAC, 'k', 'LineWidth', 1.0);
xlim([0.097, 60]); 
set(gca,'XTick',[]);
box on;


% -------------------- Row 5: DGBC --------------------
subplot(10,10,[41 42 43 44 45]);
scatter(spkTimes_DGBC, spkDGBC_y, sz, 'k', 'filled'); alpha(0.2);
ylabel('BC', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca,'XTick',[]);
 
subplot(10,10,46);
data = DGBCFiringRates(isfinite(DGBCFiringRates));
h = histogram(data, num_bins_BC); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
 
subplot(10,10,47);
data = DGBCISIs(isfinite(DGBCISIs));
h = histogram(data, num_bins_BC_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
 
subplot(10,10,48);
imagesc(lagAxis, distAxis, abs(CC_DGBC)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);
 
subplot(10,10,49);
% semilogx(f_psd_BC, Pxx_psd_BC, 'k', 'LineWidth', 1.2);
plot(f_psd_BC, Pxx_psd_BC, 'k', 'LineWidth', 1.0);
xlim([0.097, 60]);
set(gca,'XTick',[]);
box on;
 
% -------------------- Row 6: DGBCCCK --------------------
subplot(10,10,[51 52 53 54 55]);
scatter(spkTimes_DGBCCCK, spkDGBCCCK_y, sz, 'k', 'filled'); alpha(0.7);
ylabel('BCCCK', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca,'XTick',[]);
 
subplot(10,10,56);
data = DGBCCCKFiringRates(isfinite(DGBCCCKFiringRates));
h = histogram(data, num_bins_BCCCK); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
 
subplot(10,10,57);
data = DGBCCCKISIs(isfinite(DGBCCCKISIs));
h = histogram(data, num_bins_BCCCK_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
 
subplot(10,10,58);
imagesc(lagAxis, distAxis, abs(CC_DGBCCCK)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);
 
subplot(10,10,59);
% semilogx(f_psd_BCCCK, Pxx_psd_BCCCK, 'k', 'LineWidth', 1.2);
plot(f_psd_BCCCK, Pxx_psd_BCCCK, 'k', 'LineWidth', 1.0);
xlim([0.097, 60]); 
set(gca,'XTick',[]);
box on;
 
% -------------------- Row 7: DGHICAP --------------------
subplot(10,10,[61 62 63 64 65]);
scatter(spkTimes_DGHICAP, spkDGHICAP_y, sz, 'k', 'filled'); alpha(0.5);
ylabel('HICAP', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca,'XTick',[]);
 
subplot(10,10,66);
data = DGHICAPFiringRates(isfinite(DGHICAPFiringRates));
h = histogram(data, num_bins_HICAP); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
 
subplot(10,10,67);
data = DGHICAPISIs(isfinite(DGHICAPISIs));
h = histogram(data, num_bins_HICAP_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
 
subplot(10,10,68);
imagesc(lagAxis, distAxis, abs(CC_DGHICAP)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);
 
subplot(10,10,69);
% semilogx(f_psd_HICAP, Pxx_psd_HICAP, 'k', 'LineWidth', 1.2);
plot(f_psd_HICAP, Pxx_psd_HICAP, 'k', 'LineWidth', 1.0);
xlim([0.097, 60]); 
set(gca,'XTick',[]);
box on;
 
% -------------------- Row 8: DGHIPP --------------------
subplot(10,10,[71 72 73 74 75]);
scatter(spkTimes_DGHIPP, spkDGHIPP_y, sz, 'k', 'filled'); alpha(0.1);
ylabel('HIPP', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca,'XTick',[]);
 
subplot(10,10,76);
data = DGHIPPFiringRates(isfinite(DGHIPPFiringRates));
h = histogram(data, num_bins_HIPP); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
 
subplot(10,10,77);
data = DGHIPPISIs(isfinite(DGHIPPISIs));
h = histogram(data, num_bins_HIPP_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
 
subplot(10,10,78);
imagesc(lagAxis, distAxis, abs(CC_DGHIPP)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);
 
subplot(10,10,79);
% semilogx(f_psd_HIPP, Pxx_psd_HIPP, 'k', 'LineWidth', 1.2);
plot(f_psd_HIPP, Pxx_psd_HIPP, 'k', 'LineWidth', 1.0);
xlim([0.097, 60]);
set(gca,'XTick',[]);
box on;
 
% -------------------- Row 9: DGMOPP --------------------
subplot(10,10,[81 82 83 84 85]);
scatter(spkTimes_DGMOPP, spkDGMOPP_y, sz, 'k', 'filled'); alpha(0.25);
ylabel('MOPP', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
set(gca,'XTick',[]);
 
subplot(10,10,86);
data = DGMOPPFiringRates(isfinite(DGMOPPFiringRates));
h = histogram(data, num_bins_MOPP); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
 
subplot(10,10,87);
data = DGMOPPISIs(isfinite(DGMOPPISIs));
h = histogram(data, num_bins_MOPP_ISI); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
 
subplot(10,10,88);
imagesc(lagAxis, distAxis, abs(CC_DGMOPP)); axis xy; caxis(climAbs);
set(gca,'XTick',[]);
xlim([-300,300]); ylim([-1,1]);
 
subplot(10,10,89);
% semilogx(f_psd_MOPP, Pxx_psd_MOPP, 'k', 'LineWidth', 1.2);
plot(f_psd_MOPP, Pxx_psd_MOPP, 'k', 'LineWidth', 1.0);
xlim([0.097, 60]); 
set(gca,'XTick',[]); 
box on;
 
% -------------------- Row 10: DGTML --------------------
subplot(10,10,[91 92 93 94 95]);
scatter(spkTimes_DGTML, spkDGTML_y, sz, 'k', 'filled'); alpha(0.15);
ylabel('TML', 'FontSize', title_size);
xlim([low up]); ylim([ymin ymax]);
xticks(tick_positions); xticklabels(tick_labels);
xlabel('Time (sec)');
 
subplot(10,10,96);
data = DGTMLFiringRates(isfinite(DGTMLFiringRates));
h = histogram(data, num_bins_TML); E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
xlabel('FR (Hz)');
 
subplot(10,10,97);% use 80 bins, limit to 0,4000
data = DGTMLISIs(isfinite(DGTMLISIs));
h = histogram(data, 80); % num_bins_TML_ISI
E = h.BinEdges; V = h.Values; delete(h);
hold on; x = repelem(E, 2); y = [0, repelem(V, 2), 0];
fill(x, y, [0.7 0.7 0.7], 'EdgeColor','none');
plot(x, y, 'k', 'LineWidth', 1.0); box on;
xlabel('ISI (ms)');
xlim([0,4000]);
 
ax_cc_last7 = subplot(10,10,98);
imagesc(lagAxis, distAxis, abs(CC_DGTML));
axis xy; caxis(climAbs);
xlabel('Lag (ms)');
xlim([-300,300]); ylim([-1,1]);
 
subplot(10,10,99);
% semilogx(f_psd_TML, Pxx_psd_TML, 'k', 'LineWidth', 1.2);
plot(f_psd_TML, Pxx_psd_TML, 'k', 'LineWidth', 1.0);
xlim([0.097, 60]); box on;
xlabel('Freq (Hz)');
 
% ---- Colorbar in col 10 of row 10 ----
ax_cb = subplot(10,10,100);   % get the target slot
pos_cb = ax_cb.Position;
delete(ax_cb);                % remove dummy axes, so no weird label

cb7 = colorbar(ax_cc_last7);
cb7.Units = 'normalized';

w = pos_cb(3) * 0.15;         % 0.2 = narrower; try 0.15
x = pos_cb(1) + (pos_cb(3) - w)/2;

cb7.Position = [x-0.025, pos_cb(2), w, pos_cb(4)];%x-0.01, shift more left