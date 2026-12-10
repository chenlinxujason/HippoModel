function SmoothData = Smooth(bandwidth,RawData)

    kernel_size = 2 * bandwidth;
    kernel = normpdf(-kernel_size:kernel_size, 0, bandwidth);
    kernel = kernel / sum(kernel); % Normalize the kernel

    % Apply convolution to each neuron's spike train
	SmoothData=conv2(RawData,kernel,'same');
	
end

