clear;
close all;
clc;

%% Choose region to plot ('DG', 'CA3', or 'CA1')
region = 'CA1'; %DG, CA3 or CA1
%% Load region-specific parameters 
% % [Exc_ConnectionName, neuron_types, neuron_names, Connection_types1, Connection_types2] = NeuronParLocal(region);
thisFile = mfilename('fullpath');          % full path to THIS .m file
scriptDir = fileparts(thisFile);           % its directory

regionTag = upper(region);                 % 'DG', 'CA3', or 'CA1'

% 1) Input neuron names -----------------------------------------
input_names = readcell( ...
        fullfile(scriptDir, regionTag + "_cross_input_names.csv"), ...
        "Delimiter",",", "TextType","char");

% 2) Local region neuron type names ----------------------------------------------------
Localneuron_names = readcell( ...
        fullfile(scriptDir, regionTag + "_cross_localneuron_names.csv"), ...
        "Delimiter",",", "TextType","char");% string or char
% 3) Connection tables ----------------------------------------------------
ct1_tbl      = readtable(fullfile(scriptDir, regionTag + "_cross_conn_initial.csv"));
Connection_types1 = table2cell(ct1_tbl);

ct2_tbl      = readtable(fullfile(scriptDir, regionTag + "_cross_conn_opt.csv"));
Connection_types2 = table2cell(ct2_tbl);

%% Parameters common to all neurons
Integrator   = 2;   % RK method
T            = 1000;  % ms
step         = 0.1;   % ms
n            = round(T/step); % total time steps
PulseStart   = 100;   % ms
TTP          = PulseStart/1000;  % time to peak in sec
t            = step*(1:n);  % time vector
STP_U        = 0.45; % STD for Pyramidal
STP_tau_u    = 50;   % ms
STP_tau_x    = 750;  % ms
amp2         = 0;    % external current at postsynaptic neuron, pA
I2           = amp2*t;

num_connections = size(Connection_types1, 1);
num_inputs = length(input_names);
num_local_neurons = length(Localneuron_names);

figure_width = 1600;  % Adjust according to your needs
figure_height = 600;  % Adjust according to your needs

% Prepare the figure and set its position and size
figure;
set(gcf, 'Position', [100, 100, figure_width, figure_height]);

% Loop over all subplots
for i = 1:num_connections
    % Extract Wt and check if it's zero
    Wt = Connection_types1{i, 11};
    if Wt == 0
        continue;  % Skip this loop iteration if Wt = 0
    end

    % Determine the subplot index and create subplot
    subplot_index = i;  % Define subplot index as per connection type
    ax = subplot(length(input_names), length(Localneuron_names), subplot_index);  % Create subplot

    % Extract connection-specific parameters
    C2 = Connection_types1{i, 2};
    vr2 = Connection_types1{i, 3};
    vt2 = Connection_types1{i, 4};
    k2 = Connection_types1{i, 5};
    vpeak2 = Connection_types1{i, 6};
    a2 = Connection_types1{i, 7};
    b2 = Connection_types1{i, 8};
    c2 = Connection_types1{i, 9};
    d2 = Connection_types1{i, 10};
    tau_fast = Connection_types1{i, 12};
    tau_slow = Connection_types1{i, 13};
    fast_gain = Connection_types1{i, 14};
    slow_gain = Connection_types1{i, 15};
    line_style = Connection_types1{i,16};

    % Set connection-specific parameters and define spike trains
    connection_name = Connection_types1{i, 1};
    conn_type = 1;  % Excitatory
    V_rev_fast = 0;
    V_rev_slow = 0;
    spike_amp = (1/step) + 0.39;
    spike_trains1 = [zeros(1, int32(TTP*n)-1), spike_amp, zeros(1, int32(n - TTP*n))];

    % Calculate weights
    w_fast = Wt * fast_gain;
    w_slow = Wt * slow_gain;

    % Run neuron model function (replace with your actual function)
   [v2, u2, U, x, g_fast, g_slow, g_syn, I_fast, I_slow, I_syn, spike_trains2] = ...
            izhikevich_postsynaptic_neuron(Integrator, conn_type, spike_trains1, ...
            STP_U, STP_tau_u, STP_tau_x, V_rev_fast, V_rev_slow, tau_fast, ...
            tau_slow, w_fast, w_slow, C2, vr2, vt2, k2, vpeak2, a2, b2, c2, d2, T, step, I2);
        
        RATIO = round((abs(vt2-vr2))/max(abs(v2-vr2)));
        RATIO_size = 9;

    % Plot the voltage trace
    switch line_style
        case '--'
            plot(t, v2, 'r', 'LineWidth', 2, 'LineStyle',line_style);
        case '-'
            plot(t, v2, 'r', 'LineWidth', 1.4, 'LineStyle',line_style);
    end
    
    xlim([80, 280]);
    text(0.95, 0.95, sprintf('%d', RATIO), 'Units',...
                      'normalized', 'HorizontalAlignment', 'right', ...
                      'VerticalAlignment', 'top','FontSize', RATIO_size);%,'FontWeight', 'bold');
    
    switch region
        case 'DG'
            ylim([vr2 - 0.2, vr2 + 0.3]);% DG, vr2 - 0.3, vr2 + 4.7
        case 'CA3'
            ylim([vr2 - 0.3, vr2 + 4.7]);% CA3
        case 'CA1'
            ylim([vr2 - 0.3, vr2 + 4.7]);% 3.1 CA1 %[vr2 - 0.45, vr2 + 1.0];
    end
    
%     % % Add Exc Bar
%     ylim_vals = ylim;
%     vth_y = (abs(vt2 - vr2)) / 20;  % Calculate vth
%     bar_width = 15.5;  % Bar width similar to AMPA/GABA bars
%     bar_x = 130+135;  % Bar x-position
%                 
%     % % grey: [0.8,0.8,0.8], white: [1,1,1]; orange: [1,0.5,0]
%     rectangle('Position', [bar_x, vr2, bar_width, ylim_vals(2)-vr2], ...
%                'FaceColor', [1,1,1], 'EdgeColor', 'none');
% 
%     rectangle('Position', [bar_x, vr2, bar_width, vth_y], ...
%                'FaceColor', [1,0.5,0], 'EdgeColor', 'none');
  
    % Custom bar plot legend for non-zero Wt
    pos = get(ax, 'Position');
    legend_width = pos(3) * 0.3;%0.4
    legend_height = pos(4) * 0.05;%0.1
    legend_x = max(0, min(1, pos(1) + pos(3) * 0.55));
    legend_y = max(0, min(1, pos(2) + pos(4) * 0.7));

    % Calculate proportions for standardized legend
    total_gain = fast_gain + slow_gain;
    fast_proportion = fast_gain / total_gain;
    slow_proportion = slow_gain / total_gain;

    % Add legend rectangles with fixed length
    annotation('rectangle', [legend_x, legend_y, legend_width * fast_proportion, legend_height], 'FaceColor', [0.8, 0.8, 0.8], 'EdgeColor', 'none');
    annotation('rectangle', [legend_x + legend_width * fast_proportion, legend_y, legend_width * slow_proportion, legend_height], 'FaceColor', 'k', 'EdgeColor', 'none');

    clear v2;
    
    % % Place y label manually
   
% Manually add y-axis label without enabling vertical line
   set(ax, 'Box', 'off', 'XColor', 'none', 'YColor', 'none', ...
    'TickLength', [0, 0], 'XTick', [], 'YTick', []);

% Manually add y-axis label without enabling vertical line
if mod(subplot_index - 1, num_local_neurons) == 0
    pos = get(ax, 'Position'); % Get the position of the current subplot
    % Use text for vertical y-label
    text('String', input_names{ceil(subplot_index / num_local_neurons)}, ...
        'Units', 'normalized', ...
        'Position', [-0.3, 0.5], ... % Adjust position manually
        'HorizontalAlignment', 'center', ...
        'VerticalAlignment', 'middle', ...
        'Rotation', 90, ...
        'FontWeight', 'bold', ...
        'FontSize', 10, ...
        'Parent', ax); % Attach text to the current axes
end

end

for j = 1:num_local_neurons
    ax = subplot(num_inputs, num_local_neurons, j); % Select the first row
    title(Localneuron_names{j}, 'FontWeight', 'bold', 'FontSize', 10);
    
    % Remove frame and ticks for empty plots
set(ax, 'Box', 'off', 'XColor', 'none', 'YColor', 'none', ...
    'TickLength', [0, 0], 'XTick', [], 'YTick', []);


end
