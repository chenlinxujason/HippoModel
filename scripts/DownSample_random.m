function [selected_Locs_x, selected_Locs_y, spk_x, spk_y, spkTimes] = DownSample(locs, spkData, ratio)
% DOWNSAMPLE  Randomly samples neurons from the entire population,
%             including silent neurons by default.
%
%   locs      - filename (e.g., 'locs_LEC.dat') containing x,y positions
%   spkData   - 2×N matrix of spike events [time; neuronIndex]
%   ratio     - reduction factor (e.g., ratio=100 => ~1/100 of the neurons)
%
% By default, we sample from *all* neurons randomly.
%
% Uncomment the following line to exclude neurons that never fired:
%    all_neuron_indices = intersect(all_neuron_indices, unique(spkData(2,:)));
%
% Uncomment the following block to do "even" sampling across dorsal-ventral:
%    [~, sortedIdx] = sort(all_Locs_y);
%    sortedNeurons = all_neuron_indices(sortedIdx);
%    even_indices = round(linspace(1, numel(sortedNeurons), num_to_sample));
%    sampled_neuron_indices = sortedNeurons(even_indices);

    %% 1) Read the full location data (x,y) for all neurons
    fileID = fopen(locs, 'rb');
    if fileID == -1
        error('Failed to open file: %s', locs);
    end
    locsData = fread(fileID, '*single');
    fclose(fileID);

    % Reshape into 2×N array: row 1 = x-coords, row 2 = y-coords
    numPoints = length(locsData) / 2;
    locsData  = reshape(locsData, 2, numPoints);
    all_Locs_x = locsData(1, :);
    all_Locs_y = locsData(2, :);

    %% 2) Define the full set of neuron indices (including silent)
    % CARLsim uses 0-based indexing: 0..(numPoints-1)
    all_neuron_indices = 0 : (numPoints - 1);

    %% Option: Uncomment to exclude neurons that never fired:
    % all_neuron_indices = intersect(all_neuron_indices, unique(spkData(2,:)));

    %% 3) Determine how many neurons to sample
    num_to_sample = max(1, round(numPoints / ratio));

    %% 4
