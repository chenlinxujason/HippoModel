clear; close all; clc;

%% === Regions plotted together ===
regions = {'DG','CA3','CA1'};
num_regions = numel(regions);

%% === Shared folder containing this script and the six intra-region CSV files ===
thisFile  = mfilename('fullpath');
scriptDir = fileparts(thisFile);

exc_tbl_all = readtable(fullfile(scriptDir,'intra_exc_conn.csv'), ...
    'TextType','string');
name_tbl_all = readtable(fullfile(scriptDir,'intra_neuron_names.csv'), ...
    'TextType','string');
type_tbl_all = readtable(fullfile(scriptDir,'intra_neuron_types.csv'), ...
    'TextType','string');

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

%% === Intra-region PSP scales ===
common_xlim = [80,280];
% Fig. 3. Each vertical unit spans the same voltage for EPSPs and IPSPs.
panel_span = 0.5;  % mV
scale_ms = 100;
baseline_margin = 0.05;
trace_mask           = t >= common_xlim(1) & t <= common_xlim(2);

%% === First pass: load and compute all three regions ===
region_data = struct([]);
max_num_neuron_types = 0;
total_row_units = 0;
total_row_gaps = 0;

for region_idx = 1:num_regions
    region = regions{region_idx};
    regionTag = upper(string(region));

    exc_mask = strcmpi(exc_tbl_all.Region,regionTag);
    Exc_ConnectionName = exc_tbl_all.ConnectionName(exc_mask);

    name_mask = strcmpi(name_tbl_all.Region,regionTag);
    name_tbl = sortrows(name_tbl_all(name_mask,:), 'NeuronIndex');
    neuron_names = cellstr(name_tbl.NeuronName);

    type_mask = strcmpi(type_tbl_all.Region,regionTag);
    neuron_type_tbl = sortrows(type_tbl_all(type_mask,:), 'NeuronIndex');
    neuron_type_tbl.Region = [];
    neuron_type_tbl.NeuronIndex = [];
    neuron_types = table2cell(neuron_type_tbl);

    ct_tbl = readtable(fullfile(scriptDir,regionTag+"_conn.csv"));
    Connection_types = table2cell(ct_tbl);

    num_neuronType = numel(neuron_names);

    if size(neuron_types,1) ~= num_neuronType
        error('%s neuron-name and neuron-type row counts do not match.',region);
    end
    if size(Connection_types,1) ~= num_neuronType*num_neuronType
        error('%s connection table must contain %d rows.', ...
            region,num_neuronType*num_neuronType);
    end

    v2_i_all       = cell(num_neuronType,num_neuronType);
    v2_o_all       = cell(num_neuronType,num_neuronType);
    vr_all         = zeros(num_neuronType,num_neuronType);
    conn_type_all  = zeros(num_neuronType,num_neuronType);
    skip_i_all     = false(num_neuronType,num_neuronType);
    valid_all      = false(num_neuronType,num_neuronType);
    amp_psp_all    = zeros(num_neuronType,num_neuronType);

    for i = 1:num_neuronType
        for j = 1:num_neuronType
            idx = (i-1)*num_neuronType+j;

            Wt_i = Connection_types{idx,11};
            Wt_o = Connection_types{idx,12};

            if Wt_i==0 && Wt_o==0
                continue;
            end

            valid_all(i,j) = true;
            conn_name = string(Connection_types{idx,1});

            if any(strcmp(conn_name,Exc_ConnectionName))
                conn_type = 1;
                V_rev_fast = 0;
                V_rev_slow = 0;
            else
                conn_type = 2;
                V_rev_fast = -70;
                V_rev_slow = -90;
            end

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

            w_fast_i = Wt_i*fast_gain;
            w_slow_i = Wt_i*slow_gain;
            [v2_i,~,~,~,~,~,~,~,~,~,~] = izhikevich_postsynaptic_neuron( ...
                Integrator,conn_type,spike_train,STP_U,STP_tau_u,STP_tau_x, ...
                V_rev_fast,V_rev_slow,tau_fast,tau_slow,w_fast_i,w_slow_i, ...
                C2,vr2,vt2,k2,vpeak2,a2,b2,c2,d2,T,step,I2);

            w_fast_o = Wt_o*fast_gain;
            w_slow_o = Wt_o*slow_gain;
            [v2_o,~,~,~,~,~,~,~,~,~,~] = izhikevich_postsynaptic_neuron( ...
                Integrator,conn_type,spike_train,STP_U,STP_tau_u,STP_tau_x, ...
                V_rev_fast,V_rev_slow,tau_fast,tau_slow,w_fast_o,w_slow_o, ...
                C2,vr2,vt2,k2,vpeak2,a2,b2,c2,d2,T,step,I2);

            v2_i_all{i,j}      = v2_i;
            v2_o_all{i,j}      = v2_o;
            vr_all(i,j)        = vr2;
            conn_type_all(i,j) = conn_type;
            skip_i_all(i,j)    = skip_v2_i;

            if skip_v2_i
                plotted_values = v2_o(trace_mask);
            else
                plotted_values = [v2_i(trace_mask),v2_o(trace_mask)];
            end

            if conn_type==1
                amp_psp = max(plotted_values)-vr2;
            else
                amp_psp = vr2-min(plotted_values);
            end
            amp_psp_all(i,j) = max(amp_psp,0);
        end
    end

    panel_count_all = ones(num_neuronType,num_neuronType);
    epsp_mask = valid_all & conn_type_all==1;
    ipsp_mask = valid_all & conn_type_all==2;
    panel_count_all(epsp_mask) = max(1, ...
        ceil((amp_psp_all(epsp_mask)+baseline_margin)/panel_span));
    panel_count_all(ipsp_mask) = max(1, ...
        ceil((amp_psp_all(ipsp_mask)+baseline_margin)/panel_span));
    row_units = max(panel_count_all,[],2);

    region_data(region_idx).region = region;
    region_data(region_idx).Exc_ConnectionName = Exc_ConnectionName;
    region_data(region_idx).neuron_names = neuron_names;
    region_data(region_idx).neuron_types = neuron_types;
    region_data(region_idx).num_neuronType = num_neuronType;
    region_data(region_idx).v2_i_all = v2_i_all;
    region_data(region_idx).v2_o_all = v2_o_all;
    region_data(region_idx).vr_all = vr_all;
    region_data(region_idx).conn_type_all = conn_type_all;
    region_data(region_idx).skip_i_all = skip_i_all;
    region_data(region_idx).valid_all = valid_all;
    region_data(region_idx).panel_count_all = panel_count_all;
    region_data(region_idx).row_units = row_units;

    max_num_neuron_types = max(max_num_neuron_types,num_neuronType);
    total_row_units = total_row_units+sum(row_units);
    total_row_gaps = total_row_gaps+max(num_neuronType-1,0);
end

%% === One figure with identical physical PSP panel sizes ===
left_margin      = 0.020;
right_margin     = 0.018;
top_margin       = 0.022;
bottom_margin    = 0.035;
first_column_w   = 0.105;
first_column_gap = 0.012;
column_gap       = 0.007;
header_h         = 0.025;
label_font_size  = 7.5;
header_gap       = 0.007;
row_gap          = 0.008;
region_gap       = 0.025;
scale_gap        = 0.018;
scale_units      = 1;

available_width = 1-left_margin-right_margin-first_column_w-first_column_gap ...
    -(max_num_neuron_types-1)*column_gap;
panel_w = available_width/max_num_neuron_types;

fixed_height = top_margin+bottom_margin ...
    +num_regions*(header_h+header_gap) ...
    +total_row_gaps*row_gap ...
    +(num_regions-1)*region_gap+scale_gap;
panel_h = (1-fixed_height)/(total_row_units+scale_units);

if panel_h <= 0
    error('The combined intra-region layout has insufficient vertical space.');
end

figure('Units','pixels','Position',[30,30,2200,1900],'Color','w');
cursor_y = 1-top_margin;

for region_idx = 1:num_regions
    data = region_data(region_idx);

    header_y = cursor_y-header_h;
    for j = 1:data.num_neuronType
        panel_x = left_margin+first_column_w+first_column_gap ...
            +(j-1)*(panel_w+column_gap);
        annotation('textbox',[panel_x,header_y,panel_w,header_h], ...
            'String',data.neuron_names{j}, ...
            'HorizontalAlignment','center','VerticalAlignment','middle', ...
            'FontWeight','bold','FontSize',label_font_size,'EdgeColor','none');
    end

    cursor_y = header_y-header_gap;

    for i = 1:data.num_neuronType
        row_h = data.row_units(i)*panel_h;
        row_y = cursor_y-row_h;

        C1       = data.neuron_types{i, 2};
        vr1      = data.neuron_types{i, 3};
        vt1      = data.neuron_types{i, 4};
        k1       = data.neuron_types{i, 5};
        vpeak1   = data.neuron_types{i, 6};
        a1       = data.neuron_types{i, 7};
        b1       = data.neuron_types{i, 8};
        c1       = data.neuron_types{i, 9};
        d1       = data.neuron_types{i,10};
        amp1     = data.neuron_types{i,11};
        PulseEnd = data.neuron_types{i,12};

        [v1,~,~,~] = izhikevich_presynaptic_neuron( ...
            Integrator,amp1,C1,vr1,vt1,k1,vpeak1,a1,b1,c1,d1, ...
            T,step,PulseStart,PulseEnd);

        % Keep every presynaptic trace at one physical panel height.
        pre_y = row_y + (row_h-panel_h)/2;
        pre_ax = axes('Position',[left_margin,pre_y,first_column_w,panel_h]);
        plot(pre_ax,t,v1,'k','LineWidth',1.0);
        xlim(pre_ax,[80,480]);
        ylabel(pre_ax,data.neuron_names{i}, ...
            'FontWeight','bold','FontSize',label_font_size);
        set(pre_ax,'XTick',[],'YTick',[],'Box','off');
        hY = get(pre_ax,'YLabel');
        set(hY,'Units','normalized','Position',[-0.01,0.5,0]);

        for j = 1:data.num_neuronType
            if ~data.valid_all(i,j)
                continue;
            end

            panel_x = left_margin+first_column_w+first_column_gap ...
                +(j-1)*(panel_w+column_gap);
            v2_i = data.v2_i_all{i,j};
            v2_o = data.v2_o_all{i,j};
            vr2 = data.vr_all(i,j);
            conn_type = data.conn_type_all(i,j);
            skip_v2_i = data.skip_i_all(i,j);
            % Keep a constant mV per unit height, even for large PSPs.
            n_panels = data.panel_count_all(i,j);
            trace_h = n_panels*panel_h;
            span = n_panels*panel_span;
            if conn_type==1
                panel_y = row_y;
                limits = vr2 - baseline_margin + [0,span];
                color = 'r';
            else
                panel_y = row_y + row_h - trace_h;
                limits = vr2 + baseline_margin + [-span,0];
                color = 'b';
            end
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
        if i < data.num_neuronType
            cursor_y = cursor_y-row_gap;
        end
    end

    if region_idx < num_regions
        cursor_y = cursor_y-region_gap;
    end
end

%% === Input current trace at the bottom-left ===
current_data = region_data(end);
PulseEnd = current_data.neuron_types{current_data.num_neuronType,12};

current_ax = axes('Position',[left_margin,bottom_margin,first_column_w,panel_h]);
PulseStartIndex = round(PulseStart/step)+1;
PulseEndIndex = round(PulseEnd/step);
amp = zeros(1,n);
amp(PulseStartIndex:PulseEndIndex) = 100;

plot(current_ax,t,(amp/20)+1,'r','LineWidth',1.5);
xlim(current_ax,[80,480]);
ylim(current_ax,[0,10]);
set(current_ax,'Box','off','XColor','none','YColor','none');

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
