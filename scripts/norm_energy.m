% Independent reference for the PlatformIO sine environment.
fs = 100;
n = 100;
nfft = 128;
x = sin(2*pi*5*(0:n-1)/fs);
X = fft(x, nfft);
magnitude = abs(X(1:nfft/2+1));
% DC and Nyquist occur once. Interior bins have negative-frequency partners.
power = magnitude.^2;
energy = (power(1) + 2*sum(power(2:end-1)) + power(end))/(nfft*n);
assert(abs(energy - mean(x.^2)) < 1e-10);
assert(abs(energy - 0.5) < 1e-10);
fprintf('Mean square = %.6f\n', energy);
subplot(2,1,1);
plot(0:n-1, x); xlabel('Sample'); ylabel('Amplitude');
subplot(2,1,2);
stem((0:nfft/2)*fs/nfft, magnitude); xlabel('Frequency (Hz)'); ylabel('|FFT|');
