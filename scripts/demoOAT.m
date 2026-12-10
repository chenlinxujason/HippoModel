
clear all
clc
initOAT;

% init NetworkMonitor
NM = NetworkMonitor('../results/sim_hello world.dat');
%NM.plot;

% init ConnectionMonitor
CM = ConnectionMonitor('input','output','../results/');
%CM.plot('receptivefield')


nR1 = NeuronReader('../results/n_g1.dat');
nVaules1 = nR1.readValues;
voltage1 = nVaules1.v;

nR2 = NeuronReader('../results/n_g2.dat');
nVaules2 = nR2.readValues;
voltage2 = nVaules2.v;

SR = SpikeReader('../results/spk_output.dat');
spkData = SR.readSpikes; % binWindowMs

subplot(1,2,1)
plot(voltage1);
title('Input neuron(g1) voltage');
xlabel('Time(ms)');
xlim([0,200]);
ylabel('Voltage(mV)');

subplot(1,2,2)
plot(voltage2);
title('Output neuron(g2) voltage');
xlim([0,200]);
xlabel('Time(ms)');
ylabel('Voltage(mV)');

