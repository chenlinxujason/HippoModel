clear; close all; clc;

%% === Regions plotted together ===
regions = {'DG','CA3','CA1'};
num_regions = numel(regions);

%% === Shared folder ===
thisFile  = mfilename('fullpath');
scriptDir = fileparts(thisFile);

%% === Common simulation constants ===
Integrator   = 2;
T            = 1000;
step         = 0.1;
n            = round(T/step);
PulseStart   = 100;
TTP          = PulseStart/1000;
t            = step*(1:n);
STP_U        = 0.45;
STP_tau_u    = 50;
STP_tau_x    = 750;
amp2         = 0;
I2           = amp2*t;

%% === Common inter-region PSP scale ===
common_xlim = [80,280];
% Fig. 3. Each vertical unit spans the same voltage for EPSPs and IPSPs.
panel_span = 0.5;  % mV
scale_ms = 100;
baseline_margin = 0.05;
trace_mask      = t >= common_xlim(1) & t <= common_xlim(2);

%% === First pass: load and compute all three regions ===
region_data = struct([]);
max_num_local_neurons = 0;
total_row_units = 0;
total_row_gaps = 0;

for region_idx = 1:num_regions
    region = regions{region_idx};
    regionTag = upper(string(region));

    input_raw = readcell(fullfile(scriptDir, regionTag + "_cross_input_names.csv"), ...
        "Delimiter",",", "TextType","char");
    input_str = string(input_raw(:));
    input_valid = ~ismissing(input_str) & strlength(strtrim(input_str)) > 0;
    Input_names = cellstr(input_str(input_valid));

    local_raw = readcell(fullfile(scriptDir, regionTag + "_cross_localneuron_names.csv"), ...
        "Delimiter",",", "TextType","char");
    local_str = string(local_raw(:));
    local_valid = ~ismissing(local_str) & strlength(strtrim(local_str)) > 0;
    Localneuron_names = cellstr(local_str(local_valid));

    ct_tbl = readtable(fullfile(scriptDir, regionTag + "_cross_conn.csv"));
    Connection_types = table2cell(ct_tbl);

    num_inputs = numel(Input_names);
    num_local_neurons = numel(Localneuron_names);

    v2_i_all     = cell(num_inputs, num_local_neurons);
    v2_o_all     = cell(num_inputs, num_local_neurons);
    vr_all       = zeros(num_inputs, num_local_neurons);
    skip_i_all   = false(num_inputs, num_local_neurons);
    valid_all    = false(num_inputs, num_local_neurons);
    amp_epsp_all = zeros(num_inputs, num_local_neurons);

    for i = 1:num_inputs
        for j = 1:num_local_neurons
            idx = (i-1)*num_local_neurons + j;

            Wt_i = Connection_types{idx,11};
            Wt_o = Connection_types{idx,12};

            if Wt_i==0 && Wt_o==0
                continue;
            end

            valid_all(i,j) = true;

            C2      = Connection_types{idx, 2};
            vr2     = Connection_types{idx, 3};
            vt2     = Connection_types{idx, 4};
            k2      = Connection_types{idx, 5};
            vpeak2  = Connection_types{idx, 6};
            a2      = Connection_types{idx, 7};
            b2      = Connection_types{idx, 8};
            c2      = Connection_types{idx, 9};
            d2      = Connection_types{idx,10};
            tau_fast  = Connection_types{idx,13};
            tau_slow  = Connection_types{idx,14};
            fast_gain = Connection_types{idx,15};
            slow_gain = Connection_types{idx,16};

            Qflag = string(Connection_types{idx,17});
            skip_v2_i = strcmp(Qflag,"--");

            spike_train = [zeros(1,int32(TTP*n)-1), 1, ...
                zeros(1,int32(n-(TTP)*n))];

            conn_type = 1;
            V_rev_fast = 0;
            V_rev_slow = 0;

            w_fast_i = Wt_i * fast_gain;
            w_slow_i = Wt_i * slow_gain;
            [v2_i,~,~,~,~,~,~,~,~,~,~] = izhikevich_postsynaptic_neuron( ...
                Integrator,conn_type,spike_train,STP_U,STP_tau_u,STP_tau_x, ...
                V_rev_fast,V_rev_slow,tau_fast,tau_slow,w_fast_i,w_slow_i, ...
                C2,vr2,vt2,k2,vpeak2,a2,b2,c2,d2,T,step,I2);

            w_fast_o = Wt_o * fast_gain;
            w_slow_o = Wt_o * slow_gain;
            [v2_o,~,~,~,~,~,~,~,~,~,~] = izhikevich_postsynaptic_neuron( ...
                Integrator,conn_type,spike_train,STP_U,STP_tau_u,STP_tau_x, ...
                V_rev_fast,V_rev_slow,tau_fast,tau_slow,w_fast_o,w_slow_o, ...
                C2,vr2,vt2,k2,vpeak2,a2,b2,c2,d2,T,step,I2);

            v2_i_all{i,j}   = v2_i;
            v2_o_all{i,j}   = v2_o;
            vr_all(i,j)     = vr2;
            skip_i_all(i,j) = skip_v2_i;

            if skip_v2_i
                plotted_values = v2_o(trace_mask);
            else
                plotted_values = [v2_i(trace_mask), v2_o(trace_mask)];
            end
            amp_epsp_all(i,j) = max(max(plotted_values)-vr2,0);
        end
    end

    panel_count_all = ones(num_inputs,num_local_neurons);
    panel_count_all(valid_all) = max(1, ...
        ceil((amp_epsp_all(valid_all)+baseline_margin)/panel_span));
    row_units = max(panel_count_all,[],2);

    region_data(region_idx).region = region;
    region_data(region_idx).Input_names = Input_names;
    region_data(region_idx).Localneuron_names = Localneuron_names;
    region_data(region_idx).num_inputs = num_inputs;
    region_data(region_idx).num_local_neurons = num_local_neurons;
    region_data(region_idx).v2_i_all = v2_i_all;
    region_data(region_idx).v2_o_all = v2_o_all;
    region_data(region_idx).vr_all = vr_all;
    region_data(region_idx).skip_i_all = skip_i_all;
    region_data(region_idx).valid_all = valid_all;
    region_data(region_idx).panel_count_all = panel_count_all;
    region_data(region_idx).row_units = row_units;

    max_num_local_neurons = max(max_num_local_neurons,num_local_neurons);
    total_row_units = total_row_units + sum(row_units);
    total_row_gaps = total_row_gaps + max(num_inputs-1,0);
end

%% === One figure with identical physical panel sizes ===
left_margin      = 0.025;
right_margin     = 0.020;
top_margin       = 0.025;
bottom_margin    = 0.035;
label_col_w      = 0.055;
first_column_gap = 0.010;
column_gap       = 0.008;
header_h         = 0.026;
label_font_size  = 7.5;
header_gap       = 0.008;
row_gap          = 0.010;
region_gap       = 0.030;
scale_gap        = 0.020;
scale_units      = 1;

available_width = 1-left_margin-right_margin-label_col_w-first_column_gap ...
    -(max_num_local_neurons-1)*column_gap;
panel_w = available_width/max_num_local_neurons;

fixed_height = top_margin + bottom_margin ...
    + num_regions*(header_h+header_gap) ...
    + total_row_gaps*row_gap ...
    + (num_regions-1)*region_gap + scale_gap;
panel_h = (1-fixed_height)/(total_row_units+scale_units);

if panel_h <= 0
    error('The combined inter-region layout has insufficient vertical space.');
end

figure('Units','pixels','Position',[40,40,1800,1600],'Color','w');
cursor_y = 1-top_margin;

for region_idx = 1:num_regions
    data = region_data(region_idx);

    header_y = cursor_y-header_h;
    for j = 1:data.num_local_neurons
        panel_x = left_margin+label_col_w+first_column_gap ...
            +(j-1)*(panel_w+column_gap);
        annotation('textbox',[panel_x,header_y,panel_w,header_h], ...
            'String',data.Localneuron_names{j}, ...
            'HorizontalAlignment','center','VerticalAlignment','middle', ...
            'FontWeight','bold','FontSize',label_font_size,'EdgeColor','none');
    end

    cursor_y = header_y-header_gap;

    for i = 1:data.num_inputs
        row_h = data.row_units(i)*panel_h;
        row_y = cursor_y-row_h;

        label_ax = axes('Position',[left_margin,row_y,label_col_w,row_h]);
        axis(label_ax,'off');
        text(label_ax,0.95,0.5,data.Input_names{i}, ...
            'Units','normalized','HorizontalAlignment','center', ...
            'VerticalAlignment','middle','Rotation',90, ...
            'FontWeight','bold','FontSize',label_font_size);

        for j = 1:data.num_local_neurons
            if ~data.valid_all(i,j)
                continue;
            end

            panel_x = left_margin+label_col_w+first_column_gap ...
                +(j-1)*(panel_w+column_gap);
            v2_i = data.v2_i_all{i,j};
            v2_o = data.v2_o_all{i,j};
            vr2 = data.vr_all(i,j);
            skip_v2_i = data.skip_i_all(i,j);
            % Keep a constant mV per unit height, even for large PSPs.
            n_panels = data.panel_count_all(i,j);
            trace_h = n_panels*panel_h;
            span = n_panels*panel_span;
            panel_y = row_y;
            limits = vr2 - baseline_margin + [0,span];
            color = 'r';
            ax = axes('Position',[panel_x,panel_y,panel_w,trace_h],'Tag','PSP');
            hold(ax,'on');
            if ~skip_v2_i
                plot(ax,t,v2_i,'Color',[0.6 0.6 0.6],'LineWidth',1.0);
            end
            plot(ax,t,v2_o,'Color',color,'LineWidth',1.0);
            hold(ax,'off');
            xlim(ax,common_xlim);
            ylim(ax,limits);
            set(ax,'Box','off','XColor','none','YColor','none');
        end

        cursor_y = row_y;
        if i < data.num_inputs
            cursor_y = cursor_y-row_gap;
        end
    end

    if region_idx < num_regions
        cursor_y = cursor_y-region_gap;
    end
end

%% === Shared PSP scale bar (Fig. 3) ===
scale_x = 1 - right_margin - 1.5*panel_w;
scale_ax = axes('Position',[scale_x,bottom_margin,panel_w,panel_h],'Tag','PSPScale');
line(scale_ax,[0,scale_ms,scale_ms],[0,0,panel_span], ...
    'Color','k','LineWidth',1.5,'Clipping','off');
xlim(scale_ax,[0,diff(common_xlim)]);
ylim(scale_ax,[0,panel_span]);
axis(scale_ax,'off');
text(scale_ax,scale_ms/2,-0.1*panel_span,sprintf('%g ms',scale_ms), ...
    'HorizontalAlignment','center','VerticalAlignment','top', ...
    'FontSize',10,'Clipping','off');
text(scale_ax,scale_ms+6,panel_span/2,sprintf('%g mV',panel_span), ...
    'HorizontalAlignment','left','VerticalAlignment','middle', ...
    'FontSize',10,'Clipping','off');
