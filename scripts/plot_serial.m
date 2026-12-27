function plot_serial(port)
% Example: plot_serial("COM10"). Close the figure to release the port.
s = serialport(port, 115200, "Timeout", 2);
configureTerminator(s, "LF");
flush(s);
n = 100;
nfft = 128;
bins = nfft/2 + 1;
payload = zeros(1 + n + bins + 2, 1);
index = 0;

fig = figure("Name", "ArduinoBleFFT");
subplot(3,1,1);
wave = plot(0:n-1, zeros(n,1));
xlabel("Sample"); ylabel("X / test signal");
subplot(3,1,2);
spectrum = plot(0:bins-1, zeros(bins,1));
xlabel("Frequency (Hz)"); ylabel("|FFT|");
subplot(3,1,3);
history = animatedline("MaximumNumPoints", 200, "Marker", ".");
xlabel("Frame"); ylabel("Mean square");
frame = 0;

while isgraphics(fig)
    drawnow limitrate;
    if ~isgraphics(fig), break; end
    if s.NumBytesAvailable == 0
        pause(0.01);
        continue;
    end
    line = readline(s);
    if isempty(line)
        index = 0;
        continue;
    end
    value = str2double(line);
    if strtrim(line) == "FFT1"
        index = 1;
    elseif ~isfinite(value) || ~isreal(value)
        index = 0;
        fprintf("Device: %s\n", strtrim(line));
    elseif index > 0
        payload(index) = value;
        index = index + 1;
        if index <= numel(payload), continue; end
        index = 0;
        fs = payload(1);
        if fs <= 0 || ~isgraphics(fig), continue; end
        frame = frame + 1;
        set(wave, "YData", payload(2:n+1));
        set(spectrum, "XData", (0:bins-1)*fs/nfft, ...
            "YData", payload(n+2:end-2));
        addpoints(history, frame, payload(end-1));
        fprintf("Mean square %.6f | DSP %.0f us\n", payload(end-1), payload(end));
    end
end
end
