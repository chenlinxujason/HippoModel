
function meanISIs = calculateISIs(spkData)
    numNeurons = max(spkData(2,:)); % Determine the number of neurons
    meanISIs = NaN(1, numNeurons); % Preallocate the array for mean ISIs

    for neuron = 1:numNeurons % 1:numNeurons
        % Extract spike times for this neuron
        neuronSpikes = spkData(1, spkData(2,:) == neuron);
        
        % Calculate ISIs for this neuron
        ISIs = diff(neuronSpikes);

        % Compute the mean ISI if ISIs are not empty
        if ~isempty(ISIs)
            meanISIs(neuron) = mean(ISIs);
        end
    end

    % Optionally, you could remove NaN values here if you want only valid mean ISIs
    meanISIs = meanISIs(~isnan(meanISIs));  % Uncomment to use outside the function if needed
end
