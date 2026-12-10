function export_Cross_to_csv()
    region = "CA1";                             % change to CA3 / CA1 as needed
    folder = fullfile("tables", region);       % tables/DG
    if ~exist(folder,"dir"), mkdir(folder); end

    % grab the five outputs exactly as you do now
    [input_names, Localneuron_names, Connection_types1,...
        Connection_types2] = NeuronParCross(region);
    
    % 1) one‑column lists -----------------------------------------------
    writecell(input_names, fullfile(folder, region+"_cross_input_names.csv"));
    writecell(Localneuron_names,  fullfile(folder, region+"_cross_localneuron_names.csv"));

    % 2) connection tables (16 columns) ----------------------------------
    ct_headers = {'name','C','Vr','Vt','k','Vpeak','a','b','c','d', ...
                  'weight','tauFast','tauSlow','gainFast','gainSlow','DataBorrow'};

    C1 = cell2table(Connection_types1, "VariableNames", ct_headers);
    writetable(C1, fullfile(folder, region+"_cross_conn_initial.csv"));

    C2 = cell2table(Connection_types2, "VariableNames", ct_headers);
    writetable(C2, fullfile(folder, region+"_cross_conn_opt.csv"));
end
