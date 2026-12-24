function optimize_Izhi_PSP

%% Set parameters
Connection = '1';          % '1' = excitatory, '2' = inhibitory
targeted_amp = 0.131;         % mV    EPSP or IPSP amp
targeted_HHW = 19.5;         % ms HHW
initialGuess = [35.5  0.5]; % initial guess  [tau_fast  Wt]; for CA1PC type2, 0.077, 21.3
% initialGuess 25.5  0.131
lowerBound = [1.95  0.01];  % lower bounds [tau_fast  Wt]
upperBound = [30     0.2];  % upper bounds [tau_fast  Wt]
targetedValue = [21.3 0.077];
integratorChoice = 2;            % 1 = Euler, 2 = RK2
step_size = 0.05;

%% Assign memory for plotting
param_history_runs = [];   % each row = [tau_fast  Wt]
cost_history_runs  = [];   % scalar resnorm at that step
currentRun = 0;
start_points = {}; 
decayRatio = 10.75;  % used again for tauSlow display

%% output function for optimization
    function stop = outfun(x,optimValues,state)
        stop = false; % never stop the solver early
        switch state
            case 'init'
                currentRun = currentRun + 1;
                param_history_runs{currentRun} = [];
                cost_history_runs {currentRun} = [];
                start_points{currentRun} = x(:).';
            case 'iter'
                param_history_runs{currentRun}(end+1,:) = x(:).';
                cost_history_runs {currentRun}(end+1) = optimValues.resnorm;
            case 'done'
                % nothing
        end
    end

%% call optimizer

opts = optimoptions('lsqnonlin', ...
        'Algorithm','trust-region-reflective', ...   % bounded LM not allowed
        'Display','off', ...                         % MultiStart handles display
        'MaxIterations', 1e4, ...                 % really high ceilings
        'MaxFunctionEvaluations', 1e5, ...
        'FunctionTolerance', 1e-18, ... %1e-15
        'StepTolerance', 1e-18, ... %1e-15
        'OptimalityTolerance',1e-18, ... %1e-15
        'OutputFcn',@outfun);

%% Define the problem
problem = createOptimProblem('lsqnonlin', ...
            'x0',initialGuess, ...
            'objective',@objective, ...
            'lb',lowerBound,'ub',upperBound, ...
            'options',opts);

%%  MultiStart (25 random seeds)
ms = MultiStart('Display','iter','UseParallel',false);% set false

numThreads = 25; % start 25 times

[xbest,resnorm,exitflag,outputMS] = run(ms,problem,numThreads);

% choose the run with the lowest cost value
finalCosts = cellfun(@(c)c(end), cost_history_runs);
[~,bestIdx] = min(finalCosts);
param_history = param_history_runs{bestIdx};   % overwrite with BEST run
cost_history = cost_history_runs {bestIdx};
start_pt_best = start_points {bestIdx}; 

fprintf('\n***** MultiStart summary *****\n');
fprintf('Best residual norm : %.4e\n',resnorm);
fprintf('Exit flag of best  : %d\n',exitflag);
disp(outputMS)

%% Simulation start
tau_fast_opt = xbest(1);
Wt_opt       = xbest(2);
tau_slow_opt = tau_fast_opt * decayRatio;

[psp_opt, hhw_opt] = simulate_psp(tau_fast_opt,Wt_opt);    % <-- uses step=0.05 now

residual = [psp_opt - targeted_amp ;
            hhw_opt - targeted_HHW];
cost     = residual.'*residual;

fprintf('\n***** Best solution *****\n');
fprintf('tau_fast = %.6f ms   Wt = %.6f\n',tau_fast_opt,Wt_opt);
fprintf('PSP      = %.6f mV   target = %.6f mV\n',psp_opt,targeted_amp);
fprintf('HHW      = %.6f ms   target = %.6f ms\n',hhw_opt,targeted_HHW);
fprintf('squared-error cost = %.4e\n',cost);
fprintf('residual vector    = [% .4e  % .4e]\n',residual);

%% Generate figure
figure('Name','Optimisation trace','Color','w');
subplot(2,1,1)
plot(0:numel(cost_history)-1,cost_history,'k-o','LineWidth',1.2,...
     'MarkerFaceColor','k');
xlabel('Iteration'); ylabel('Squared-error cost'); grid on;
title('Objective value');

subplot(2,1,2)
plot(param_history(:,1),param_history(:,2),'k-o','LineWidth',1.2); hold on
plot(start_pt_best(1),start_pt_best(2), 'ro','MarkerFaceColor','r','MarkerSize',8);
%plot(initialGuess(1),initialGuess(2),'ro','MarkerFaceColor','r','MarkerSize',8); % start

plot(xbest(1),xbest(2), 'bo','MarkerFaceColor','b','MarkerSize',8);% final point
plot(targetedValue(1),targetedValue(2), 'ko','MarkerFaceColor','k','MarkerSize',8);
xlabel('\tau_{fast}  (ms)'); ylabel('W_t');
title('Parameter path (best run)');
legend({'trajectory','start','final','targeted point'},'Location','best');
axis equal; grid on;


%% objective function
    function res = objective(x)
        tau_fast = x(1);
        Wt       = x(2);

        [psp, hhw] = simulate_psp(tau_fast,Wt);

        % residuals: want both to be zero
        res = [psp - targeted_amp ;
               hhw - targeted_HHW];
    end

%% simulate PSP
    function [peak_amp, HHW] = simulate_psp(tau_fast, Wt)

        % ======= everything below this line is 99 % your original code ===
        % (Only two lines are overwritten: tau_fast and Wt)
        close all;            % <-- keep plots off during optimisation
        step_size   = 0.1;         % ms
        PulseStart = 100;     % ms
        PulseEnd   = PulseStart + 210.258;
        T          = PulseEnd + 100;
        n          = round(T/step_size);
        t          = step_size*(1:n);

%         decayRatio = 4.54;% CA1 PC Exc=4.54; CA1 INs Exc=4.17; DG Exc 6.57; other Inh = 10.75
        tau_slow   = tau_fast * decayRatio;

        fast_gain  = 1.0;
        slow_gain  = 0.97;
        w_fast     = Wt * fast_gain;
        w_slow     = Wt * slow_gain;

        % ===== Your big block of neuron-parameter options ================
        % Keep **exactly** what you had; here we show only one preset.
%         pre_neuron = 'CA1 PC (type4 NASP) modify';
%         k1=0.76; a1=0.001; b1=18.93; d1=24; C1=1169;
%         vr1=-63.21; vt1=-36.21; vpeak1=59.92; c1=-41.15;
        
        pre_neuron = 'CA1 PC (type2 ASP) modify';
        k1=1.25;a1= 0.001;b1= -38.7;d1= 43;C1= 23;
        vr1= -65;%-69.75; -65
        vt1= -42;%-46.56; -42
        vpeak1= 24.57;c1= -54.88;

        % Postsynaptic parameters clone presynaptic ones
        C2=C1; vr2=vr1; vt2=vt1; k2=k1; vpeak2=vpeak1;
        a2=a1; b2=b1; c2=c1; d2=d1;

        % ----- reversal potentials by connection type -------------------
        switch Connection
            case '1'
                V_rev_fast = 0;   V_rev_slow = 0;
            case '2'
                V_rev_fast = -70; V_rev_slow = -90;
        end

        % ----- presynaptic neuron (ignored, we overwrite spike train) ----
        amp1 = 397;    % not important for one-spike PSP
        [~,~,~,~] = izhikevich_presynaptic_neuron( ...
                     integratorChoice, amp1, C1,vr1,vt1,k1, ...
                     vpeak1,a1,b1,c1,d1,T,step_size,PulseStart,PulseEnd);

        % one synthetic spike at PulseStart (converted to “delta” of area 1)
        spike_amp = (1/step_size)+0.39;
        spikeTrain = zeros(1,n);
        spikeTrain(round(PulseStart/step_size)+1)  = spike_amp;

        % ----- run postsynaptic cell ------------------------------------
        I2 = zeros(1,n);                       % no tonic input
        STP_U=0.45; STP_tau_u=50; STP_tau_x=750;

        [v2,~,~,~,~,~,~,~,~,~,~] = ...
            izhikevich_postsynaptic_neuron( ...
                integratorChoice, str2double(Connection), spikeTrain, ...
                STP_U,STP_tau_u,STP_tau_x, ...
                V_rev_fast,V_rev_slow, ...
                tau_fast,tau_slow,w_fast,w_slow, ...
                C2,vr2,vt2,k2,vpeak2,a2,b2,c2,d2,T,step_size,I2);

        % ----- PSP amplitude & HHW --------------------------------------
        switch Connection
            case '1'                     % EPSP
                peak_amp = max(v2) - vr2;
                halfH = (vr2 + max(v2))/2;
                idx1 = find(v2 >= halfH,1,'first');
                idx2 = find(v2 >= halfH,1,'last');
            otherwise                     % IPSP
                peak_amp = min(v2) - vr2;
                halfH = (vr2 + min(v2))/2;
                idx1 = find(v2 <= halfH,1,'first');
                idx2 = find(v2 <= halfH,1,'last');
        end
        HHW = (idx2-idx1)*step_size;           % ms
    end
% ------------------------------------------------------------------------
end
