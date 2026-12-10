function SurrogateNoise = GenerateSurrogateData(RealData)

numTrials = size(RealData, 2); % Number of trials 
numNeurons = size(RealData{1}, 1); % Number of neurons 

% Pre-allocate SurrogateNoise as a 1x80 cell array
SurrogateNoise = cell(1, numTrials); 

% Loop through each trial
for j = 1:numTrials
    
    trialRealData = RealData{j}; % Get the real data for the current trial (62xnum_bins matrix)
    
    numBins = size(trialRealData, 2); % Number of time bins
    surrogateTrialData = zeros(numNeurons, numBins);
    
    % Generate a single permutation for the time bins, applied to all neurons in the trial
    perm = randperm(numBins); % Generate a random permutation for the columns (time bins)
    
    % Loop through each neuron and apply the permutation to the time bins
    for i = 1:numNeurons
        surrogateTrialData(i, :) = trialRealData(i, perm); % Apply permutation to the row (neuron)
    end
    
    % Store the surrogate data for this trial
    SurrogateNoise{j} = surrogateTrialData;
end

end

%% Apply a unique permutation to each trial
% for i = 1:numTrials
%     for j = 1:numNeurons
%         % Generate a random permutation for the current trial
%         sampleSize = size(RealData{j,i}, 2);
%         perm = randperm(sampleSize);
%         
%         % Shuffle using the generated permutation
%         SurrogateNoise{j,i} = RealData{j,i}(perm);
%     end
% end