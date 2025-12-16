/**
 * DETECTOR DE AUDIO EN TIEMPO REAL (Autocorrelación)
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <libhackrf/hackrf.h>
#include "ringbuffer.h"

// --- CONFIGURACIÓN RADIO ---
#define SAMPLE_RATE 2000000
#define FREQUENCY   100500000
#define GAIN_LNA    32
#define GAIN_VGA    20

// --- CONFIGURACIÓN DSP ---
#define DECIMATION 10
#define WINDOW_SIZE 20000
#define THRESHOLD_ENERGY 500.0 
#define THRESHOLD_AUTOCORR 0.4 // Ajustar si hay falsos positivos con ruido

RingBuffer rb;
volatile int running = 1;

// --- Callback HackRF (Productor) ---
int rx_callback(hackrf_transfer* transfer) {
    if (running) {
        rb_write_block(&rb, (int8_t*)transfer->buffer, transfer->valid_length);
    }
    return 0;
}

// --- Hilo DSP (Consumidor) ---
void *dsp_thread(void *arg) {
    float last_i = 0, last_q = 0, prev_discrim = 0;
    double sum_en = 0, sum_prod = 0, sum_sq = 0;
    int count = 0;

    printf("Iniciando Detección...\n");

    while(running) {
        if (rb_available(&rb) >= (2 * DECIMATION)) {
            // Leer y convertir
            int8_t raw_i = rb_read(&rb);
            int8_t raw_q = rb_read(&rb);
            float i = (float)((uint8_t)raw_i) - 128.0f;
            float q = (float)((uint8_t)raw_q) - 128.0f;

            // Diezmado
            for(int k=0; k < (DECIMATION-1)*2; k++) rb_read(&rb);

            // DSP
            sum_en += (i*i + q*q);
            float discrim = (last_i * q) - (i * last_q);
            
            // Autocorrelación
            sum_prod += (discrim * prev_discrim);
            sum_sq += (discrim * discrim);
            
            last_i = i; last_q = q; prev_discrim = discrim;
            count++;

            // Decisión
            if (count >= WINDOW_SIZE) {
                double avg_en = sum_en / count;
                
                if (avg_en > THRESHOLD_ENERGY) {
                    double rho = 0;
                    if (sum_sq > 0) rho = sum_prod / sum_sq;

                    if (rho > THRESHOLD_AUTOCORR && rho < 0.95) {
                        // --- AQUÍ DETECTA AUDIO ---
                        printf("\r\033[1;32m[SI AUDIO]\033[0m E:%.0f Rho:%.2f   ", avg_en, rho);
                    } 
                    else if (rho >= 0.95) {
                        printf("\r[SILENCIO] E:%.0f Rho:%.2f   ", avg_en, rho);
                    }
                    else {
                        printf("\r[ RUIDO  ] E:%.0f Rho:%.2f   ", avg_en, rho);
                    }
                } else {
                    printf("\r[ BAJA SEÑAL ] E:%.0f        ", avg_en);
                }
                fflush(stdout);
                sum_en=0; sum_prod=0; sum_sq=0; count=0;
            }
        } else {
            usleep(1000);
        }
    }
    return NULL;
}

int main() {
    hackrf_init();
    hackrf_device* dev;
    if (hackrf_open(&dev) != HACKRF_SUCCESS) {
        printf("Error: HackRF no encontrado.\n");
        return 1;
    }

    hackrf_set_sample_rate(dev, SAMPLE_RATE);
    hackrf_set_freq(dev, FREQUENCY);
    hackrf_set_lna_gain(dev, GAIN_LNA);
    hackrf_set_vga_gain(dev, GAIN_VGA);
    hackrf_set_amp_enable(dev, 0);

    rb_init(&rb);

    pthread_t th;
    pthread_create(&th, NULL, dsp_thread, NULL);

    hackrf_start_rx(dev, rx_callback, NULL);

    printf("Presiona ENTER para salir...\n");
    getchar();

    running = 0;
    hackrf_stop_rx(dev);
    hackrf_close(dev);
    hackrf_exit();
    pthread_join(th, NULL);
    return 0;
}