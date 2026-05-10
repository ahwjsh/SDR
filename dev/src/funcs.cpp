
std::vector<int> generate_bits(std::vector<int> &bits, int size)
{
    for (int i = 0; i < size; i++)
    {
        bits.push_back(rand() % 2);
    }
    return bits;
}

std::vector<int> modulator(std::vector<int> &bits)
{
    for (int i = 0; i < bits.size(); i++)
    {
        bits[i] = bits[i] * 2 - 1;
    }
    return bits;
}

std::vector<int> upsampling(std::vector<int> &bits, std::vector<int> &new_bits)
{
    for (int i = 0; i < bits.size() * 10; i++)
    {
        if (i % 10 == 0)
        {
            new_bits.push_back(bits[i / 10]);
        }
        else
        {
            new_bits.push_back(0);
        }
    }
    return new_bits;
}

std::vector<int> convolution(std::vector<int> &bits, std::vector<int> &new_bits)
{
    std::vector<int> h{1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    int sum = 0;
    for (int n = 0; n < bits.size(); n++)
    {
        for (int k = 0; k < 10; k++)
        {
            if (n - k >= 0)
            {
                sum += h[k] * bits[n - k];
            }
        }
        new_bits.push_back(sum);
        sum = 0;
    }
    return new_bits;
}

std::vector<float> ted(std::vector<std::complex<double>> rx_samples)
{
    float K1, K2, p1, p2 = 0;
    float BnTs = 0.1;
    float Kp = 0.02;
    float Nsps = 10;
    float zeta = sqrt(2) / 2;
    float theta = (BnTs / Nsps) / (zeta + (0.25 / zeta));
    K1 = (-4 * zeta * theta) / ((1 + 2 * zeta * theta + pow(theta, 2)) * Kp);
    K2 = (-4 * pow(theta, 2)) / ((1 + 2 * zeta * theta + pow(theta, 2)) * Kp);
    int tau = 0;
    float err;
    std::vector<float> errof;

    errof.push_back(0);
    for (int i = 0; i < rx_samples.size() - Nsps; i += Nsps)
    {
        err = (rx_samples[i + Nsps + tau].real() - rx_samples[i + tau]).real() * rx_samples[i + (Nsps / 2) + tau].real() + (rx_samples[i + Nsps + tau].imag() - rx_samples[i + tau]).imag() * rx_samples[i + (Nsps / 2) + tau].imag();
        p1 = err * K1;
        p2 = p2 + p1 + err * K2;

        if (p2 > 1)
        {
            p2 = p2 - 1;
        }

        if (p2 < -1)
        {
            p2 = p2 + 1;
        }
        tau = round(p2 * Nsps);
        errof.push_back(i + Nsps + tau);
    }
    return errof;
}
