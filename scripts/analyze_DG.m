clear
clc
clear
close all
initOAT;

%% Define necessary variables for generationg plot and histogram
alp = 0.6;

low = 51000;up = 52000; % in ms 30000 to 32000; 10000 95000
tickStep = 1000;  % 1 seconds in ms
myTicks = low : tickStep : up;
myTickLabels_s = myTicks / 1000;% in second

sz = 1;
title_size = 8.0;

%% load data 
locsDGGC = 'locs_DGGC.dat';
% locsDGGC = 'locs_DGGC(9IN 6600MEC).dat';% locs_DGGC(9IN 66000MEC).dat
% locsDGGC = 'locs_DGGC(9IN 66000MEC).dat';% locs_DGGC(9IN 66000MEC).dat

% SR_DGGC = SpikeReader('../results/spk_DG_GC_Gene(9-12sec 0.48Hz).dat');% Gene
% SR_DGGC = SpikeReader('../results/spk_DG_GC_8IN_scaleWt.dat');% correct!
SR_DGGC = SpikeReader('../results/spk_DG_GC_8IN_Gene.dat');
% SR_DGGC = SpikeReader('../results/spk_DG_GC.dat');

% locsDGGC = 'locs_DGAAC.dat';
% SR_DGGC = SpikeReader('../results/spk_DG_AAC.dat');

% locsDGGC = 'locs_CA3PC.dat';
% SR_DGGC = SpikeReader('../results/spk_CA3_PC.dat');

% locsDGGC = 'locs_CA1PC.dat';
% SR_DGGC = SpikeReader('../results/spk_CA1_PC.dat');

% locsDGGC = 'locs_CA3TL.dat';
% SR_DGGC = SpikeReader('../results/spk_CA3_TL.dat');



spkData_DGGC = SR_DGGC.readSpikes(-1); % binWindowMs
%spkData_DGGC = SR_DGGC.readSpikes(100);% for PCA, using 100ms binned windows size,[binWindows,numNeurons]

[locs_x_DGGC,locs_y_DGGC,spkDGGC_x,spkDGGC_y,spkTimes_DGGC] = ...
    AccessLocationData(locsDGGC,spkData_DGGC);
% 
fig1 = figure(1);
scatter(spkTimes_DGGC,spkDGGC_y,sz,'k','filled');
% ylabel('Dorso-Ventral(mm)');
ylabel('GC dorsal ventral(mm)','FontSize',title_size);
xlabel('Time(ms)');
% xlim([0,60000]);
xlim([low,up]);

%% Method 1: Stripe-based local population PSD (0.5mm y-bands)
binSize = 5; % ms 5ms probably good as GC spike sparser, so smllaer bin has lots of 0
Fs = 1000 / binSize;
stripe_height = 0.25; % mm, can adjust t0 0.25
y_min = 0;
y_max = 10;

n_stripes = (y_max-y_min)/stripe_height; % 20

duration_ms = max(spkTimes_DGGC);

edges = low:binSize:up;
nbins = length(edges)-1;



% Precompute binned spike counts for all neurons
% Each neuron: gather all its spike times
n_neurons = length(locs_y_DGGC);
binned_spikes = zeros(nbins, n_neurons);
for k = 1:n_neurons
    this_y = locs_y_DGGC(k);
    
    % Find spikes for this neuron (faster: use neuron index, not y-location)
    %spike_mask = (spkDGGC_y == this_y); % 
    spike_mask = (spkDGGC_y == this_y) & (spkTimes_DGGC >= low) & (spkTimes_DGGC < up);% only consider [low,up]

    spikes_k = spkTimes_DGGC(spike_mask);
    binned_spikes(:, k) = histcounts(spikes_k, edges)';
end

% For each stripe, sum over neurons in that y-range
local_pop_stripes = zeros(nbins, n_stripes);
y_edges = y_min:stripe_height:y_max; % 0,0.5,...,10

for i = 1:n_stripes
    y_lo = y_edges(i);
    y_hi = y_edges(i+1);
    stripe_neurons = find(locs_y_DGGC >= y_lo & locs_y_DGGC < y_hi);
    if isempty(stripe_neurons)
        local_pop_stripes(:,i) = 0; % or NaN
    else
        local_pop_stripes(:,i) = sum(binned_spikes(:,stripe_neurons),2);
    end
end

% PSD for each stripe
fig3 = figure('Position', [100 100 1400 900]);
for i = 1:n_stripes
    [pxx, f] = pwelch(local_pop_stripes(:,i), [], [], [], Fs);
    pxx_db = 10*log10(pxx);
    
%     subplot(5,4,i);% 0.5mm height
    subplot(5,8,i);% 0.25mm height
    
    plot(f, pxx_db, 'k');
%     xlim([0 20]);% [0,20]
    y_lo = y_edges(i);
    y_hi = y_edges(i+1);
    title(sprintf('y = %.1f~%.1f mm', y_lo, y_hi), 'FontSize', 8);
    if mod(i-1,4)==0
        ylabel('Power (dB/Hz)');
    end
    if i > 16
        xlabel('Freq (Hz)');
    end
    set(gca, 'FontSize', 8);
end
sgtitle('Stripe-based Local Population PSDs Across Dorsal-Ventral Axis (0.25mm stripes)', 'FontSize', 14);

%% Method 2: avg(summing) PSD

% % Settings for analysis
% binSize = 2;  % ms bins for high temporal resolution (good for gamma)
% edges = low:binSize:up;
% 
% % Compute population firing rate (PSTH)
% %pop_rate = histcounts(spkTimes_DGGC, edges);
% pop_rate = histcounts(spkData_DGGC(1,:), edges);% both works
% 
% % pop_rate_sm = pop_rate;
% 
% % Optional smoothing for spectrum (Gaussian kernel)
% gaussSigma = 4; % in bins (adjust as needed, try 2-3)
% if gaussSigma > 0
%     kernel = fspecial('gaussian', [1 7*gaussSigma], gaussSigma);
%     pop_rate_sm = conv(pop_rate, kernel, 'same');
% else
%     pop_rate_sm = pop_rate;
% end

%% Method 3: per neuron PSD, no smoothing
% binSize = 2; % bin size in ms
% Fs = 1000 / binSize; % Hz
% 
% % spkDataBined_DGGC = SR_DGGC.readSpikes(binSize);% may take too many CPU RAM!
% 
% % Define dorsal-ventral regions
% ventral_idx = find(locs_y_DGGC >= 0 & locs_y_DGGC < 3.3);
% intermediate_idx = find(locs_y_DGGC >= 3.3 & locs_y_DGGC < 6.7);
% dorsal_idx = find(locs_y_DGGC >= 6.7 & locs_y_DGGC <= 10);
% 
% rng(0); % For reproducibility
% 
% % Sample 4 random neurons from each region
% n_sample = 5;
% 
% num_neurons = n_sample .*3;% 3 regions
% 
% ventral_sample = ventral_idx(randperm(length(ventral_idx), min(n_sample, length(ventral_idx))));
% intermediate_sample = intermediate_idx(randperm(length(intermediate_idx), min(n_sample, length(intermediate_idx))));
% dorsal_sample = dorsal_idx(randperm(length(dorsal_idx), min(n_sample, length(dorsal_idx))));
% 
% region_names = {'Dorsal', 'Intermediate', 'Ventral'};
% 
% % Sampled neurons
% sampled_neurons = [dorsal_sample; intermediate_sample; ventral_sample];
% 
% %% Bin -- start
% duration_ms = max(spkTimes_DGGC);
% edges = 0:binSize:(duration_ms+binSize);
% nbins = length(edges)-1;   
% 
% start_bin = floor(low / binSize) + 1;
% end_bin = floor(up / binSize);
% start_bin = max(start_bin, 1);
% end_bin = min(end_bin, nbins);
% 
% spkDataBined_DGGC_small = zeros(nbins, num_neurons);
% 
% for k = 1:num_neurons
%     this_y = locs_y_DGGC(sampled_neurons(k));
%     % Find spikes for this neuron
%     spike_mask = spkDGGC_y == this_y;
%     spikes_k = spkTimes_DGGC(spike_mask);
%     spkDataBined_DGGC_small(:, k) = histcounts(spikes_k, edges)';
% end
% %% Bin -- END
% 
% %% Plot
% 
% 
% fig2 = figure('Position', [100 100 1200 900]);
% for i = 1:3
%     for j = 1:n_sample
%         idx = (i-1)*n_sample + j;
%         spike_train = spkDataBined_DGGC_small(start_bin:end_bin, idx);
%         [pxx, f] = pwelch(spike_train, [], [], [], Fs);
%         pxx_db = 10*log10(pxx);
%         subplot(3, n_sample, idx);
%         plot(f, pxx_db, 'k');
%         title(sprintf('Neuron %d (y=%.2f mm)', sampled_neurons(idx), locs_y_DGGC(sampled_neurons(idx))), 'FontSize', 8);
%         if j == 1
%             ylabel(region_names{i}, 'FontWeight', 'bold');
%         end
%         if i == 3
%             xlabel('Freq (Hz)');
%         end
%         set(gca, 'FontSize', 8);
%     end
% end
% sgtitle('Per-Neuron PSDs Across Dorsal-Ventral', 'FontSize', 14);
% % Add common Y label:
% han = axes(fig2, 'visible', 'off'); 
% han.YLabel.Visible = 'on';
% set(han, 'Position', [0.03 0 1 1]); % 0.03 usually avoids overlap, but you can tweak
% ylabel(han, 'Power (dB/Hz)', 'FontSize', 12, 'FontWeight', 'bold');