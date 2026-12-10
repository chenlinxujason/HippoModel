clear
clc
clear
close all
initOAT;

%% Define necessary variables for generationg plot and histogram
low = 40;up = 42;sz = 1;
random_seed = 44; % Modify this as needed


%% Read Simulated Data (only simulated 120,000 sec = 2mins)
locsCA3PC = 'locs_CA3PC.dat';

SR_CA3PC = SpikeReader('../results/spk_CA3_PC(0.58Hz correct).dat');
%SR_CA3PC = SpikeReader('../results/spk_CA3_PC.dat');
spkData_CA3PC = SR_CA3PC.readSpikes(-1);

[locs_x_CA3PC,locs_y_CA3PC,spkCA3PC_x,spkCA3PC_y,spkTimes_CA3PC] = ...
    AccessLocationData(locsCA3PC,spkData_CA3PC);

scatter(spkTimes_CA3PC/1000,spkCA3PC_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
alpha(1.0);title('CA3 PC','FontSize',6.6);
% xlim([0,60000]);
xlim([low,up]);xlabel('Time(sec)');

%% Read real data (896,000 sec = 15mins,only dorsal; mainly PC; only 20 neurons)

% % Data is from another directory, so using the full path
spkCA3_real = readtable('~/CARLsim/projects/grid_cells/File1-spikes(20150320 - CA3 only).xlsx');
channels = spkCA3_real.Channel;  % Channel column
units = spkCA3_real.Unit;        % Unit column
CA3timestamps = spkCA3_real.Timestamp;  % Timestamp column
%CA3timestamps = CA3timestamps*1000;% covert to ms

% Generate unique neuron indices based on Channel and Unit
[~, ~, CA3neuron_indices] = unique([channels units], 'rows');

% Create the 2-row matrix
CA3_realdata = [CA3timestamps'; CA3neuron_indices'];
num_CA3neurons = max(CA3neuron_indices);


%% Define anatomical location thresholds 3.33 6.67
ventral_threshold = 3.33;dorsal_threshold = 6.67;

numNeurons = length(locs_y_CA3PC);  % Total number of neurons
totalNeurons = max(spkData_CA3PC(2,:)); % This should match numNeurons

% Mapping neuron indices from spkData_CA3PC to the reversed order in locs_y_CA3PC
reversedIndices = numNeurons - spkData_CA3PC(2,:) + 1;
reversedLocs_y_CA3PC = locs_y_CA3PC(end:-1:1); 

% Now find the indices of neurons in each category based on reversedLocs_y_CA3PC
ventralIndicesReversed = find(reversedLocs_y_CA3PC < ventral_threshold);  % Use reversedLocs_y_CA3PC for correct mapping
intermediateIndicesReversed = find(reversedLocs_y_CA3PC > ventral_threshold & reversedLocs_y_CA3PC < dorsal_threshold);
dorsalIndicesReversed = find(reversedLocs_y_CA3PC >= dorsal_threshold);

% Mapping back to original indices for ventral, intermediate, and dorsal
interIndices = numNeurons - intermediateIndicesReversed + 1;
dorsalIndices = numNeurons - dorsalIndicesReversed + 1;

% ventralIndices = numNeurons - ventralIndicesReversed + 1;
ventralOriginalIndices = numNeurons - ventralIndicesReversed + 1;
ventralIndices = ventralOriginalIndices(ventralOriginalIndices <= totalNeurons);


%% Compare real and simulated data
% Filter out silent neurons (no spikes) from the simulated data
unique_simulated_neurons = unique(spkData_CA3PC(2, :)); % List of all simulated neurons
spike_counts = histcounts(spkData_CA3PC(2, :), [unique_simulated_neurons'; max(unique_simulated_neurons) + 1]); % Count spikes per neuron
active_neurons = unique_simulated_neurons(spike_counts > 0); % Keep only neurons with spikes

% find active dorsal neuron
active_dorsal_neurons = intersect(active_neurons, dorsalIndices); % Active dorsal neurons

% Randomly sample a subset of simulated neurons
rng(random_seed);
num_random_samples = 10; % Minimal number of repetitions required: 7485.47

num_sample_neurons = min(num_CA3neurons, length(active_dorsal_neurons));
sampled_dorsal_neurons = randsample(active_dorsal_neurons, num_sample_neurons);

% Filter spike data for sampled dorsal neurons
sampled_dorsal_sim_indices = ismember(spkData_CA3PC(2, :), sampled_dorsal_neurons);
sampled_dorsal_spkData = spkData_CA3PC(:, sampled_dorsal_sim_indices); % Filtered spike data

sampled_dorsal_spkData = sampled_dorsal_spkData/1000;% convert to sec

sampled_dorsal_y = spkCA3PC_y(sampled_dorsal_neurons); % Corresponding y-locations

% Rescale the neuron indices for plotting
min_dorsal_index = min(sampled_dorsal_neurons);
max_dorsal_index = max(sampled_dorsal_neurons);
rescaled_dorsal_indices = round((sampled_dorsal_spkData(2, :) - min_dorsal_index) / ...
 (max_dorsal_index - min_dorsal_index) * (num_CA3neurons - 1)) + 1;

% Replace the neuron indices in the sampled spike data
rescaled_dorsal_spkData = [sampled_dorsal_spkData(1, :); rescaled_dorsal_indices];

%% Calculate firing rates for real data
CA3RealFiringRates = calculateFiringRates(CA3_realdata); % Calculate firing rates
CA3RealFiringRates = CA3RealFiringRates(2:end); % Remove the 0 index

%% Calculate firing rates for simulated dorsal neurons
unique_sampled_dorsal_neurons = unique(sampled_dorsal_spkData(2, :)); % Unique sampled dorsal neuron indices

% Adjust neuron indices to start from 0 for calculateFiringRates
for i = 1:num_sample_neurons
    sampled_dorsal_spkData(2, sampled_dorsal_spkData(2, :) == unique_sampled_dorsal_neurons(i)) = i - 1; % Map to 0-based indices
end

% Calculate firing rates for the sampled dorsal neurons
sampled_CA3simPCFiringRates = calculateFiringRates(sampled_dorsal_spkData);

% Initialize firing rates array for all real neurons and assign the sampled rates
CA3simPCFiringRates = zeros(num_CA3neurons, 1); % Initialize with zeros
CA3simPCFiringRates(1:num_sample_neurons) = sampled_CA3simPCFiringRates; % Assign sampled rates

%% Create 2x2 Plot: Raster and Firing Rate Comparisons
fig3 = figure(3);

subplot(2,2,1);
scatter(CA3_realdata(1, :), CA3_realdata(2, :), 8, 'k', 'filled');
xlim([low, up]);% raster, use low and up
ylabel('Neuron Index'); ylim([0, 25]);
title('Real Data Raster');

subplot(2,2,2);
scatter(1:num_CA3neurons, CA3RealFiringRates, 15, 'r', 'filled');
ylabel('Firing Rate (Hz)');ylim([0,25]);
title('Firing Rate (Real Data)');
grid on;

subplot(2,2,3);
scatter(sampled_dorsal_spkData(1, :), sampled_dorsal_spkData(2, :), 8, 'b', 'filled');
xlim([low, up]);% raster, use low and up
ylabel('Neuron Index'); ylim([0, 25]);
title('Simulated Data Raster');xlabel('Time(ms)'); 

subplot(2,2,4);
scatter(1:num_CA3neurons, CA3simPCFiringRates, 15, 'b', 'filled');
xlabel('Neuron Index');
ylabel('Firing Rate (Hz)');ylim([0,25]);
title('Firing Rate (Simulated Data)');
grid on;

%% latent dynamics
startValue=1;% 1ms
midValue=100;% 100ms
numPoints=20;% 20
logInterval = log10(midValue / startValue);% 2
endValue = midValue * 10^(logInterval);% 10000
logVector1 = logspace(log10(startValue), log10(midValue), numPoints);
logVector2 = logspace(log10(midValue), log10(endValue), numPoints);

% Combine the vectors
logVector = unique([logVector1 logVector2]);
kernel_width_pool = logVector(logVector<=300);%<=300

numPermutation = 1; % At least 30 to generate smooth curve
numPC = 4;

bin_width = 0.001; % Bin size in seconds
%kernel_width = 127.42; % Gaussian kernel bandwidth in ms
max_time = ceil(max(sampled_dorsal_spkData(1, :))); % Use max simulated time

time_range = 0:bin_width:max_time; % Aligned time bins
num_bins = length(time_range) - 1;

% % Bin Spike Trains - method1 works
binned_real = zeros(num_sample_neurons, num_bins);
binned_sim = zeros(num_sample_neurons, num_bins);

% Populate the binned spike matrix (rows: neurons, cols: time points)
for neuron = 1:num_sample_neurons
    real_spike_times = CA3_realdata(1, CA3_realdata(2, :) == neuron); % Timestamps for this neuron
    binned_real(neuron, :) = histcounts(real_spike_times, time_range); % Bin the spikes

    sim_spike_times = sampled_dorsal_spkData(1, sampled_dorsal_spkData(2, :) == neuron - 1); % 0-based indexing
    binned_sim(neuron, :) = histcounts(sim_spike_times, time_range); % Bin the spikes
end

% % Permute
perm_real = zeros(size(binned_real)); % Same size as binned_real
perm_sim = zeros(size(binned_sim));   % Same size as binned_sim

% Generate a single permutation for the columns
perm = randperm(size(binned_real, 2)); % Random permutation of column indices

% Apply the permutation to each row
for neuron = 1:num_sample_neurons
    perm_real(neuron, :) = binned_real(neuron, perm); % Permute the columns of the current row
    perm_sim(neuron, :) = binned_sim(neuron, perm);   % Permute the columns of the current row
end
%% Define lag range for autocorrelation and cross-correlation
max_lag = 200; % Limit the lag to 500 bins (adjust as needed based on your data)
num_lags = 2 * max_lag + 1;

%% Autocorrelation
% Preallocate matrix for selected lags
autocorr_real = zeros(num_sample_neurons, num_lags);
autocorr_sim = zeros(num_sample_neurons, num_lags);

% Calculate autocorrelation for real data
for neuron = 1:num_sample_neurons
    full_autocorr = xcorr(binned_real(neuron, :), max_lag, 'coeff'); % Compute up to max_lag
    autocorr_real(neuron, :) = full_autocorr; % Store only the required lags
end

% Calculate autocorrelation for simulated data
for neuron = 1:num_sample_neurons
    full_autocorr = xcorr(binned_sim(neuron, :), max_lag, 'coeff'); % Compute up to max_lag
    autocorr_sim(neuron, :) = full_autocorr; % Store only the required lags
end

% Plot mean autocorrelation across neurons
lag_times = (-max_lag:max_lag) * bin_width;
autocorr_range = [min([autocorr_real(:); autocorr_sim(:)]), max([autocorr_real(:); autocorr_sim(:)])];

figure;
subplot(2, 1, 1);
imagesc(lag_times, 1:num_sample_neurons, autocorr_real, autocorr_range);
colormap jet;
colorbar;
xlabel('Lag (seconds)');
ylabel('Neuron Index');
title('Autocorrelation: Real Data');
set(gca, 'YDir', 'normal'); % Ensure y-axis is not flipped

% Plot autocorrelation for all neurons (Simulated Data)
subplot(2, 1, 2);
imagesc(lag_times, 1:num_sample_neurons, autocorr_sim, autocorr_range);
colormap jet;
colorbar;
xlabel('Lag (seconds)');
ylabel('Neuron Index');
title('Autocorrelation: Simulated Data');
set(gca, 'YDir', 'normal'); % Ensure y-axis is not flipped


%% Cross-correlation
% Preallocate matrix for cross-correlation
crosscorr_real_sim = zeros(num_sample_neurons, num_lags);

% Calculate cross-correlation between real and simulated data
for neuron = 1:num_sample_neurons
    full_crosscorr = xcorr(binned_real(neuron, :), binned_sim(neuron, :), max_lag, 'coeff'); % Compute up to max_lag
    crosscorr_real_sim(neuron, :) = full_crosscorr; % Store only the required lags
end

% Plot mean cross-correlation across neurons
crosscorr_range = [min(crosscorr_real_sim(:)), max(crosscorr_real_sim(:))];

figure;
imagesc(lag_times, 1:num_sample_neurons, crosscorr_real_sim, crosscorr_range);
colormap jet;
colorbar;
xlabel('Lag (seconds)');
ylabel('Neuron Index');
title('Cross-Correlation: Real vs Simulated Data');
set(gca, 'YDir', 'normal'); % Ensure y-axis is not flipped

%% Smooth and PCA+CCA
for stdIdx = 1:length(kernel_width_pool)
    kernel_width = kernel_width_pool(stdIdx);
% % Smooth spike trains
    smoothed_real = Smooth(kernel_width,binned_real);
    smoothed_sim = Smooth(kernel_width,binned_sim);
    smoothed_perm_real = Smooth(kernel_width,perm_real);
    smoothed_perm_sim = Smooth(kernel_width,perm_sim);

%% PCA on Real and Simulated Data
% Map the time range to binned data indices
bin_low = find(time_range >= low, 1, 'first'); % First bin index for the low timestamp
bin_up = find(time_range <= up, 1, 'last'); % Last bin index for the up timestamp

[coeff_real, score_real, latent_real] = pca(smoothed_real');
[coeff_sim, score_sim, latent_sim] = pca(smoothed_sim');

[coeff_perm_real, score_perm_real, latent_perm_real] = pca(smoothed_perm_real');
[coeff_perm_sim, score_perm_sim, latent_perm_sim] = pca(smoothed_perm_sim');

%% CCA on PCA Scores
[A,B,r_real,U,V] = canoncorr(score_real, score_sim);
[A_perm,B_perm,r_perm,U_perm,V_perm] = canoncorr(score_perm_real, score_perm_sim);

type = 'multiply';
[R_total, Rxy, Ryx] = ReBaCCA(U(:,1:3), V(:,1:3),...
              r_real(:,1:3), smoothed_real', smoothed_sim', type);
[R_total_perm, Rxy_perm, Ryx_perm] = ReBaCCA(U_perm(:,1:3), V_perm(:,1:3),...
              r_perm(:,1:3), smoothed_perm_real', smoothed_perm_sim', type);

 R_real(stdIdx) = R_total;% ReBaCCA rVE
 R_perm(stdIdx) = R_total_perm;
end

diff = R_real - R_perm;
[indx,indy] = max(diff);%indy is the index when maximal difference reached
opt_std = kernel_width_pool(indy);

figure;
semilogx(kernel_width_pool,R_real,'b'); hold on; 
semilogx(kernel_width_pool,R_perm,'r'); hold on;
semilogx(kernel_width_pool,diff,'k'); hold off; legend('Rreal','Rnoise','Diff');
xlabel('Standard Deviation(ms)');ylabel('Correlation');
xlim([min(kernel_width_pool),max(kernel_width_pool)]);

%% Generate 4x2 Figure
figure;

max_rate = max([smoothed_real(:); smoothed_sim(:)]);

% 1st row: Raster plots
subplot(4,2,1); % Real data raster
scatter(CA3_realdata(1, :), CA3_realdata(2, :), 8, 'k', 'filled');
% xlim([low, up]);% raster, use low and up
ylabel('Neuron Index'); ylim([0, 25]);
title('Real Data Raster');

subplot(4,2,2); % Simulated data raster
scatter(sampled_dorsal_spkData(1, :), sampled_dorsal_spkData(2, :), 8, 'b', 'filled');
% xlim([low, up]);% raster, use low and up
ylabel('Neuron Index'); ylim([0, 25]);
title('Simulated Data Raster');

% 2nd row: Heatmaps of firing rates
subplot(4,2,3); % Real data firing rate heatmap
imagesc(smoothed_real); % Rows: neurons, Cols: time points
% xlim([bin_low, bin_up]);% firing rate, use bin_low and bin_up
ylabel('Neuron Index');
title('Real Data Firing Rate');
set(gca, 'XTick', linspace(bin_low, bin_up, 5)); % Adjust x-axis ticks to show time points
set(gca, 'XTickLabel', time_range(get(gca, 'XTick')));% Replace bin indices with time points
set(gca, 'YDir', 'normal'); % Reverse y-axis direction
colormap jet;
c = colorbar; % Add color bar
ylabel(c, 'Firing Rate (Hz)'); % Label the color bar
caxis([0 max_rate]); % Set color bar range

subplot(4,2,4); % Simulated data firing rate heatmap
imagesc(smoothed_sim); % Rows: neurons, Cols: time points
% xlim([bin_low, bin_up]);% firing rate, use bin_low and bin_up
ylabel('Neuron Index');
title('Simulated Data Firing Rate');
set(gca, 'XTick', linspace(bin_low, bin_up, 5)); % Adjust x-axis ticks to show time points
set(gca, 'XTickLabel', time_range(get(gca, 'XTick')));% Replace bin indices with time points
set(gca, 'YDir', 'normal'); % Reverse y-axis direction
colormap jet;
c = colorbar; % Add color bar
ylabel(c, 'Firing Rate (Hz)'); % Label the color bar
caxis([0 max_rate]); % Set color bar range

subplot(4,2,5); % Real data PCA scores
plot(score_real(:, 1:3));
% xlim([bin_low, bin_up]);% PCA, use bin_low and bin_up
ylabel('PC Score');
set(gca, 'XTick', linspace(bin_low, bin_up, 5)); % Adjust x-axis ticks to show time points
set(gca, 'XTickLabel', time_range(get(gca, 'XTick')));% Replace bin indices with time points
title('Real Data PCA Scores');
legend('PC1', 'PC2', 'PC3');

subplot(4,2,6); % Simulated data PCA scores
plot(score_sim(:, 1:3));
% xlim([bin_low, bin_up]);% PCA, use bin_low and bin_up
ylabel('PC Score');
set(gca, 'XTick', linspace(bin_low, bin_up, 5)); % Adjust x-axis ticks to show time points
set(gca, 'XTickLabel', time_range(get(gca, 'XTick')));% Replace bin indices with time points
title('Simulated Data PCA Scores');
legend('PC1', 'PC2', 'PC3');

% 4th row: CCA scores
subplot(4,2,7); % CCA U (Real Data)
plot(U(:, 1:3));
% xlim([bin_low, bin_up]);% CCA, use bin_low and bin_up
xlabel('Time(sec)');
ylabel('Canonical Score (U)');
set(gca, 'XTick', linspace(bin_low, bin_up, 5)); % Adjust x-axis ticks to show time points
set(gca, 'XTickLabel', time_range(get(gca, 'XTick')));% Replace bin indices with time points
title('CCA Real Data (U)');
legend('U1', 'U2', 'U3');

subplot(4,2,8); % CCA V (Simulated Data)
plot(V(:, 1:3));
% xlim([bin_low, bin_up]);% CCA, use bin_low and bin_up
xlabel('Time(sec)');
ylabel('Canonical Score (V)');
set(gca, 'XTick', linspace(bin_low, bin_up, 5)); % Adjust x-axis ticks to show time points
set(gca, 'XTickLabel', time_range(get(gca, 'XTick')));% Replace bin indices with time points
title('CCA Simulated Data (V)');
legend('V1', 'V2', 'V3');

