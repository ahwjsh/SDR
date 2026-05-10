#include "main_header.h"
#include "gui_func_header.h"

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

std::vector<std::complex<float>> convolution_2(const std::vector<std::complex<float>> &rx_bits)
{
    // Коэффициенты КИХ-фильтра (все = 1, длина 10)
    std::vector<float> h{1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f, 1.f};
    
    std::vector<std::complex<float>> result;
    result.reserve(rx_bits.size());  // предвыделение памяти для производительности
    
    for (int n = 0; n < rx_bits.size(); n++)
    {
        std::complex<float> sum(0.f, 0.f);
        
        // Свёртка: суммируем последние 10 отсчётов с весами h[k]
        for (size_t k = 0; k < h.size(); k++)
        {
            if (n >= k)  // проверка границы, чтобы не выйти за начало массива
            {
                sum += h[k] * rx_bits[n - k];
            }
        }
        result.push_back(sum);
    }
    return result;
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

int main()
{
    SoapySDRKwargs args = {};
    SoapySDRKwargs_set(&args, "driver", "plutosdr");
    if (1)
    {
        SoapySDRKwargs_set(&args, "uri", "usb:");
    }
    else
    {
        SoapySDRKwargs_set(&args, "uri", "ip:192.168.2.1");
    }
    SoapySDRKwargs_set(&args, "direct", "1");
    SoapySDRKwargs_set(&args, "timestamp_every", "1920");
    SoapySDRKwargs_set(&args, "loopback", "0");
    SoapySDRDevice *sdr = SoapySDRDevice_make(&args);
    SoapySDRKwargs_clear(&args);
    int sample_rate = 1e6;
    int carrier_freq = 800e6;
    SoapySDRDevice_setSampleRate(sdr, SOAPY_SDR_RX, 0, sample_rate);
    SoapySDRDevice_setFrequency(sdr, SOAPY_SDR_RX, 0, carrier_freq, NULL);

    SoapySDRDevice_setSampleRate(sdr, SOAPY_SDR_TX, 0, sample_rate);
    SoapySDRDevice_setFrequency(sdr, SOAPY_SDR_TX, 0, carrier_freq, NULL);

    size_t channels[] = {0};
    SoapySDRDevice_setGain(sdr, SOAPY_SDR_RX, channels[0], 50.0);
    SoapySDRDevice_setGain(sdr, SOAPY_SDR_TX, channels[0], -10.0);
    int channel_count = 1;
    SoapySDRStream *rxStream = SoapySDRDevice_setupStream(sdr, SOAPY_SDR_RX, SOAPY_SDR_CS16, channels, channel_count, NULL);
    SoapySDRStream *txStream = SoapySDRDevice_setupStream(sdr, SOAPY_SDR_TX, SOAPY_SDR_CS16, channels, channel_count, NULL);

    SoapySDRDevice_activateStream(sdr, rxStream, 0, 0, 0);
    SoapySDRDevice_activateStream(sdr, txStream, 0, 0, 0);
    size_t rx_mtu = SoapySDRDevice_getStreamMTU(sdr, rxStream);
    size_t tx_mtu = SoapySDRDevice_getStreamMTU(sdr, txStream);

    int16_t tx_buff[2 * tx_mtu];
    int16_t rx_buffer[2 * rx_mtu];
    for (size_t i = 0; i < 2; i++)
    {
        tx_buff[0 + i] = 0xffff;
        tx_buff[10 + i] = 0xffff;
    }

    const long timeoutUs = 400000;
    long long last_time = 0;

    FILE *txfile = fopen("txdata.pcm", "wb");
    FILE *rxfile = fopen("rxdata.pcm", "wb");
    size_t iteration_count = 10;

    sdr_global all_bits;
    
    int size = 100;
    
    std::vector<int> I_bits;
    std::vector<int> I_bits2;
    std::vector<int> I_bits3;

    generate_bits(I_bits, size);
    modulator(I_bits);
    upsampling(I_bits, I_bits2);
    convolution(I_bits2, I_bits3);

    int k = 0;
    for (int i = 0; i <= 2 * tx_mtu; i += 2)
    {
        tx_buff[i] = (int16_t)(24000 * I_bits3[k]);
        tx_buff[i + 1] = 0;
        k++;
        // printf("%d %d ", tx_buff[i], tx_buff[i + 1]);
    }

    fwrite(tx_buff, 2 * tx_mtu * sizeof(int16_t), 1, txfile);

    std::vector<std::complex<int16_t>> rx_samples;
    int16_t I_rx, Q_rx;

    for (size_t buffers_read = 0; buffers_read < iteration_count; buffers_read++)
    {
        void *rx_buffs[] = {rx_buffer};
        int flags;
        long long timeNs;

        int sr = SoapySDRDevice_readStream(sdr, rxStream, rx_buffs, rx_mtu, &flags, &timeNs, timeoutUs);

        // создаем вектор с комплексными числами
        rx_samples.resize(sr);
        if (sr > 0)
        {
            // std::cout << 1 << std::endl;
            for (int i = 0; i < sr; ++i)
            {
                I_rx = rx_buffer[2 * i] / 24000;
                Q_rx = rx_buffer[2 * i + 1];
                rx_samples[i] = std::complex<float>(I_rx, Q_rx);
            }
        }

        fwrite(rx_buffer, 2 * rx_mtu * sizeof(int16_t), 1, rxfile);

        last_time = timeNs;

        long long tx_time = timeNs + (4 * 1000 * 1000);

        for (size_t i = 0; i < 8; i++)
        {
            uint8_t tx_time_byte = (tx_time >> (i * 8)) & 0xff;
            tx_buff[2 + i] = tx_time_byte << 4;
        }
        void *tx_buffs[] = {tx_buff};
        flags = SOAPY_SDR_HAS_TIME;
        int st = SoapySDRDevice_writeStream(sdr, txStream, (const void *const *)tx_buffs, tx_mtu, &flags, tx_time, timeoutUs);
    }
    fclose(txfile);
    fclose(rxfile);

    // for (const auto &el : rx_samples)
    // {
    //     std::cout << el.real() << el.imag() << std::endl;
    // }

    all_bits.rx_bits.resize(rx_samples.size());

    all_bits.I_bits_rx.resize(rx_samples.size()); // выделяем память
    all_bits.Q_bits_rx.resize(rx_samples.size());
    for (int i = 0; i <= rx_samples.size(); i++)
    {
        all_bits.rx_bits[i]=rx_samples[i];
        all_bits.I_bits_rx[i] = rx_samples[i].real();
        all_bits.Q_bits_rx[i] = rx_samples[i].imag();   
    }
    convolution_2(all_bits.rx_bits);

    // тут я застряла на указателях. Надо переписать функцию свертки, чтобы там передавался вектор с комплексными числами
    // далее надо добавить тед - временную синхронизацию
    // частотная синхронизация


    std::thread gui_thread(run_gui, &all_bits);
    gui_thread.join();

    SoapySDRDevice_deactivateStream(sdr, rxStream, 0, 0);
    SoapySDRDevice_deactivateStream(sdr, txStream, 0, 0);

    SoapySDRDevice_closeStream(sdr, rxStream);
    SoapySDRDevice_closeStream(sdr, txStream);

    SoapySDRDevice_unmake(sdr);

    return 0;
}