function ratio = bandpower_ratio(f, Pxx, band, refBand)
    % band/refBand are [f1 f2] in Hz
    % Pxx must be one-sided PSD; f is frequency vector.
    if isempty(f) || isempty(Pxx)
        ratio = NaN;
        return;
    end

    f = f(:);
    Pxx = Pxx(:);

    % clip reference band to available frequency range
    fmin = max(refBand(1), min(f));
    fmax = min(refBand(2), max(f));
    if fmax <= fmin
        ratio = NaN;
        return;
    end

    % theta band also clipped
    b1 = max(band(1), min(f));
    b2 = min(band(2), max(f));
    if b2 <= b1
        ratio = NaN;
        return;
    end

    % integrate PSD using trapezoidal rule
    idxRef = (f >= fmin) & (f <= fmax);
    idxBand = (f >= b1) & (f <= b2);

    Pref  = trapz(f(idxRef),  Pxx(idxRef));
    Pband = trapz(f(idxBand), Pxx(idxBand));

    if Pref <= 0 || isnan(Pref)
        ratio = NaN;
    else
        ratio = Pband / Pref;
    end
end