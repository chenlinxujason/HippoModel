function meanISIs = calculateISIs(spkData, low, up)
    % spkData: [2 x N], row1=time(ms), row2=neuronID (0-based, CARLsim style)
    % Computes MEAN ISI per neuron (ms) within [low, up).
    % Default behavior: keep ACTIVE neurons only (>=2 spikes in window).
    % (Mean ISI is undefined for <2 spikes; we drop those neurons.)
    %
    % Note: ISI denominator issue is "windowing" not a divisor; we fix it by
    %       computing ISIs only from spikes that lie inside [low, up).

    if isempty(spkData)
        meanISIs = [];
        return;
    end

    % restrict window
    mask   = (spkData(1,:) >= low) & (spkData(1,:) < up);
    spkWin = spkData(:, mask);

    if isempty(spkWin)
        meanISIs = [];
        return;
    end

    ids = spkWin(2,:);
    tms = spkWin(1,:);

    maxID = max(ids);
    meanISIs = NaN(maxID + 1, 1);   % per neuron ID 0..maxID

    % compute per-neuron mean ISI
    for neuronIndex = 0:maxID
        neuronSpikes = tms(ids == neuronIndex);
        if numel(neuronSpikes) >= 2
            neuronSpikes = sort(neuronSpikes);
            isi = diff(neuronSpikes);               % ms
            meanISIs(neuronIndex + 1) = mean(isi);  % ms
        end
    end

    % ACTIVE neurons only (>=2 spikes in window)
    meanISIs = meanISIs(isfinite(meanISIs));

    % ---- To INCLUDE silent neurons (comment OUT the line above) ----
    % meanISIs(~isfinite(meanISIs)) = 0;   % keep silent / <2-spike neurons as 0 ms
end
