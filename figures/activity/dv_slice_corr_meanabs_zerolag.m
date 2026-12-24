function [meanR, vals, groupOfNeuron] = dv_slice_corr_meanabs_zerolag(spkT, spkY, spkId, edgesY, binMS, K, mode, seed)
% mode:
%   'sequential'        : original DV-slice behavior using edgesY (needs spkY)
%   'random_groups'     : shuffle NEURON IDs once, split into K groups (needs spkId)
%   'random_loc_groups' : shuffle LOCATION-IDs once (from spkY), split into K groups (ignores spkId)

    if nargin < 6 || isempty(K),    K = numel(edgesY)-1; end
    if nargin < 7 || isempty(mode), mode = 'sequential'; end
    if nargin < 8, seed = []; end

    if isempty(spkT)
        meanR = NaN; vals = []; groupOfNeuron = [];
        return;
    end

    % ----- time binning (same as before) -----
    t0 = min(spkT);
    t1 = max(spkT);
    edgesT = t0:binMS:(t1+binMS);
    nbins  = numel(edgesT) - 1;

    switch lower(mode)

        % ==========================================================
        % ORIGINAL: DV sequential slices
        % ==========================================================
        case 'sequential'
            N = numel(edgesY) - 1;
            X = zeros(N, nbins);

            for s = 1:N
                inBin = (spkY >= edgesY(s)) & (spkY < edgesY(s+1));
                ti = spkT(inBin);
                if isempty(ti), continue; end
                ti = ti(ti >= edgesT(1) & ti < edgesT(end));
                if isempty(ti), continue; end
                X(s,:) = histcounts(ti, edgesT);
            end

            groupOfNeuron = [];

        % ==========================================================
        % RANDOM: group by neuron ID (spkId)
        % ==========================================================
        case 'random_groups'
            if nargin < 3 || isempty(spkId)
                error('random_groups mode requires spkId (neuron IDs per spike).');
            end

            ids = unique(spkId(:));
            M = numel(ids);
            if M < 2
                meanR = NaN; vals = []; groupOfNeuron = [];
                return;
            end

            K = min(K, M);
            if ~isempty(seed), rng(seed); end
            perm = ids(randperm(M));

            base  = floor(M / K);
            extra = mod(M, K);

            groups = cell(K,1);
            idx = 1;
            for g = 1:K
                ng = base + (g <= extra);
                groups{g} = perm(idx:idx+ng-1);
                idx = idx + ng;
            end

            X = zeros(K, nbins);
            for g = 1:K
                inG = ismember(spkId, groups{g});
                tg = spkT(inG);
                if isempty(tg), continue; end
                tg = tg(tg >= edgesT(1) & tg < edgesT(end));
                if isempty(tg), continue; end
                X(g,:) = histcounts(tg, edgesT);
            end

            groupOfNeuron = [];  % optional: you can output groups if you want

        % ==========================================================
        % RANDOM: group by location ID (from spkY, quantized)
        % ==========================================================
        case 'random_loc_groups'
            % Quantize spkY so "same neuron location" matches reliably.
            % Choose a tolerance small enough to not merge nearby neurons.
            tol = 1e-6; % mm; adjust if your loc file precision is coarser
%             key = round(spkY(:) / tol) * tol;   % "location ID" per spike?? why round???
             key = spkY(:);
            ids = unique(key);
            M = numel(ids);
            if M < 2
                meanR = NaN; vals = []; groupOfNeuron = [];
                return;
            end

            K = min(K, M);
            if ~isempty(seed), rng(seed); end
            perm = ids(randperm(M));  % shuffle locations ONCE

            base  = floor(M / K);
            extra = mod(M, K);

            groups = cell(K,1);
            idx = 1;
            for g = 1:K
                ng = base + (g <= extra);
                groups{g} = perm(idx:idx+ng-1);
                idx = idx + ng;
            end

            X = zeros(K, nbins);
            for g = 1:K
                inG = ismember(key, groups{g});
                tg = spkT(inG);
                if isempty(tg), continue; end
                tg = tg(tg >= edgesT(1) & tg < edgesT(end));
                if isempty(tg), continue; end
                X(g,:) = histcounts(tg, edgesT);
            end

            groupOfNeuron = []; % optional

        otherwise
            error('Unknown mode: %s', mode);
    end

    % ----- correlation across groups (zero-lag) -----
    if size(X,1) < 2
        meanR = NaN; vals = []; return;
    end

    R = corrcoef(X');
    vals = R(triu(true(size(R,1)),1));
    vals = vals(~isnan(vals));
    vals = abs(vals);
    meanR = mean(vals);
end