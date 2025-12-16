#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <dirent.h>
#include "ringbuffer.h"

// Ruta donde buscará los archivos binarios (ejecutando desde la raíz del proyecto)
#define INPUT_FOLDER "./data/bin"

// Configuración DSP
#define DECIMATION 10
#define WINDOW_SIZE 20000

// UMBRALES (Ajustar según resultados)
#define THRESHOLD_ENERGY 500.0
#define THRESHOLD_AUTOCORR 0.4  // < 0.2 Ruido, > 0.4 Audio

RingBuffer rb;

void process_file(const char *filepath, const char *filename) {
    FILE *fp = fopen(filepath, "rb");
    if (!fp) { printf("Error abriendo: %s\n", filename); return; }

    rb_init(&rb);
    int8_t *temp_buf = malloc(16384);
    
    float last_i = 0, last_q = 0;
    float prev_discrim = 0;
    double sum_energy = 0;
    double sum_prod_lag1 = 0;
    double sum_sq_discrim = 0;
    int count = 0;
    
    int audio_count = 0, silence_count = 0, noise_count = 0;
    int running = 1;

    printf("\nAnalizando: %s ...\n", filename);

    while(running) {
        // Leer disco
        if (rb_available(&rb) < (RB_SIZE/2)) {
            int read = fread(temp_buf, 1, 16384, fp);
            if (read > 0) rb_write_block(&rb, temp_buf, read);
            else running = 0;
        }

        // DSP
        while (rb_available(&rb) >= (2 * DECIMATION)) {
            int8_t r_i = rb_read(&rb);
            int8_t r_q = rb_read(&rb);
            for(int k=0; k < (DECIMATION-1)*2; k++) rb_read(&rb); // Diezmado

            float i = (float)r_i; 
            float q = (float)r_q;

            // 1. Energía
            sum_energy += (i*i + q*q);

            // 2. Discriminador
            float discrim = (last_i * q) - (i * last_q);
            
            // 3. Autocorrelación Lag-1
            sum_prod_lag1 += (discrim * prev_discrim);
            sum_sq_discrim += (discrim * discrim);
            
            last_i = i; last_q = q; prev_discrim = discrim;
            count++;

            if (count >= WINDOW_SIZE) {
                double avg_en = sum_energy / count;
                
                if (avg_en > THRESHOLD_ENERGY) {
                    double rho = 0;
                    if (sum_sq_discrim > 0) rho = sum_prod_lag1 / sum_sq_discrim;

                    if (rho < THRESHOLD_AUTOCORR) noise_count++; // Energía alta pero sin patrón (Ruido fuerte)
                    else if (rho > 0.95) silence_count++; // Patrón perfecto (Portadora)
                    else audio_count++; // Patrón variable (Audio)
                } else {
                    noise_count++; // Energía baja
                }
                
                sum_energy = 0; sum_prod_lag1 = 0; sum_sq_discrim = 0; count = 0;
            }
        }
    }

    printf("  [RESULTADOS] Audio: %d | Silencio: %d | Ruido: %d\n", audio_count, silence_count, noise_count);
    
    if (audio_count > silence_count && audio_count > noise_count) 
        printf("  >> CONCLUSIÓN: CONTIENE AUDIO\n");
    else if (silence_count > audio_count) 
        printf("  >> CONCLUSIÓN: PORTADORA VACÍA (Silencio)\n");
    else 
        printf("  >> CONCLUSIÓN: RUIDO / SIN SEÑAL\n");

    free(temp_buf);
    fclose(fp);
}

int main() {
    DIR *d;
    struct dirent *dir;
    char filepath[1024];

    d = opendir(INPUT_FOLDER);
    if (!d) {
        perror("No puedo abrir la carpeta data/bin");
        return 1;
    }

    while ((dir = readdir(d)) != NULL) {
        if (strstr(dir->d_name, ".bin") != NULL) {
            snprintf(filepath, sizeof(filepath), "%s/%s", INPUT_FOLDER, dir->d_name);
            process_file(filepath, dir->d_name);
        }
    }
    closedir(d);
    return 0;
}