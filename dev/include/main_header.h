#include <SoapySDR/Device.h>  // Инициализация устройства
#include <SoapySDR/Formats.h> // Типы данных, используемых для записи сэмплов
#include <stdio.h>            //printf
#include <stdlib.h>           //free
#include <stdint.h>
#include <complex.h>
#include <stdio.h>
#include <iostream>
#include <vector>

#include <GL/glew.h>
#include <SDL2/SDL.h>

#include <chrono>
#include <thread>
#include <cmath> 

#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl2.h"
#include "imgui.h"
#include "implot.h"

typedef struct bits
{
    std::vector<std::complex<float>> rx_bits; //после приема
    std::vector<float> I_bits_rx; 
    std::vector<float> Q_bits_rx;
    std::vector<std::complex<float>> rx_bits_2;



} sdr_global;




