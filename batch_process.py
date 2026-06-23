import os
import subprocess

# --- CONFIGURACIÓN DEL LOTE ---
# Aquí cambias la carpeta y las iteraciones según la "talla"
carpeta_instancias = "Instancias/instancias_100" # Ajustable but mantener formato
iteraciones = "1000"  # Ajustable

# Parámetros fijos
ejecutable = "./Final.exe" # Asegúrate de que coincida con el nombre de tu .exe
semilla = "67"
alpha = "0.24"
omega_v = "100"
omega_d = "1"
omega_geo = "400"

# --- MOTOR DE EJECUCIÓN ---
print(f"Iniciando lote para: {carpeta_instancias}")
print("-" * 40)

# Recorrer todos los archivos de la carpeta
for archivo in os.listdir(carpeta_instancias):
    if archivo.endswith(".txt"):
        ruta_completa = os.path.join(carpeta_instancias, archivo)
        
        print(f"Procesando: {archivo}...")
        
        # Armar el comando exacto que escribirías en la consola
        comando = [
            ejecutable, 
            ruta_completa, 
            semilla, alpha, omega_v, omega_d, omega_geo, iteraciones
        ]
        
        # Ejecutar el C++ y esperar a que termine
        # Si se cae por X motivo, el try/except evita que el lote completo muera
        try:
            subprocess.run(comando, check=True)
        except subprocess.CalledProcessError:
            print(f"⚠️ Error al procesar {archivo}. Saltando a la siguiente...")

print("-" * 40)
print("¡Lote completado con éxito! Revisa tu carpeta de Resultados.")