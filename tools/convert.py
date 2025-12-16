import numpy as np
import os
import glob

# Rutas relativas asumiendo que ejecutas este script desde la carpeta 'tools'
INPUT_DIR = "../data/npy"
OUTPUT_DIR = "../data/bin"

# Asegurar que existan directorios
if not os.path.exists(INPUT_DIR):
    print(f"ERROR: No existe la carpeta {INPUT_DIR}")
    exit()

os.makedirs(OUTPUT_DIR, exist_ok=True)

# Buscar todos los .npy
files = glob.glob(os.path.join(INPUT_DIR, "*.npy"))

if not files:
    print(f"No se encontraron archivos .npy en {INPUT_DIR}")
    exit()

print(f"Encontrados {len(files)} archivos. Iniciando conversión...\n")

for file_path in files:
    filename = os.path.basename(file_path)
    filename_bin = filename.replace(".npy", ".bin")
    output_path = os.path.join(OUTPUT_DIR, filename_bin)
    
    try:
        # Cargar
        data = np.load(file_path).flatten()
        
        # Normalizar (-128 a 127) para formato HackRF
        max_val = np.max(np.abs(data))
        if max_val == 0: max_val = 1
        scale_factor = 127.0 / max_val
        
        # Intercalar I, Q
        interleaved = np.empty((data.size * 2,), dtype=np.int8)
        interleaved[0::2] = (np.real(data) * scale_factor).astype(np.int8)
        interleaved[1::2] = (np.imag(data) * scale_factor).astype(np.int8)
        
        # Guardar
        interleaved.tofile(output_path)
        print(f"[OK] {filename} -> {filename_bin}")
        
    except Exception as e:
        print(f"[ERROR] {filename}: {e}")

print("\nConversión terminada.")