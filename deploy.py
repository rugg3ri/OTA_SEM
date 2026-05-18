import os
import sys
import shutil
import subprocess
import json

# ==========================================
# CONFIGURACIÓN (¡Cámbialo por tus rutas reales!)
# ==========================================
SERVER_FOLDER = r"C:\Users\Roberto\OneDrive - UPV\Escritorio\OTA_SERVER" 
JSON_FILENAME = "version.json" # O como se llame el archivo que lee tu servidor
BIN_NAME = "OTA_SEM.bin"
DOWNLOAD_URL_BASE = "http://172.20.10.4:8000"
# ==========================================

def update_version_txt(new_version):
    with open("version.txt", "w") as f:
        f.write(new_version)
    print(f"[1/4] version.txt actualizado a: {new_version}")

def build_project():
    print("[2/4] Compilando el firmware (idf.py build)...")
    subprocess.run(["idf.py", "reconfigure"], shell=True) # <-- OBLIGATORIO para que lea la nueva versión
    result = subprocess.run(["idf.py", "build"], shell=True)
    if result.returncode != 0:
        print("Error en la compilación. Abortando.")
        sys.exit(1)

def copy_to_server():
    src_bin = os.path.join("build", BIN_NAME)
    dst_bin = os.path.join(SERVER_FOLDER, BIN_NAME)
    
    if not os.path.exists(src_bin):
        print(f"No se encontró el binario: {src_bin}")
        sys.exit(1)
        
    shutil.copy2(src_bin, dst_bin)
    print(f"[3/4] Binario movido a {SERVER_FOLDER}")

def update_server_json(new_version):
    json_path = os.path.join(SERVER_FOLDER, JSON_FILENAME)
    data = {
        "version": new_version,
        "file_url": f"{DOWNLOAD_URL_BASE}/{BIN_NAME}"
    }
    with open(json_path, "w") as f:
        json.dump(data, f, indent=4)
    print(f"[4/4] JSON del servidor actualizado con la nueva versión.")

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Uso: python deploy.py <NUEVA_VERSION>")
        print("Ej:  python deploy.py 2.0.1-UPV")
        sys.exit(1)
        
    new_version = sys.argv[1].strip()
    print(f"=== INICIANDO DESPLIEGUE OTA: {new_version} ===")
    
    update_version_txt(new_version)
    build_project()
    copy_to_server()
    update_server_json(new_version)
    
    print("=== ¡DESPLIEGUE FINALIZADO CORRECTAMENTE! ===")
    print("En 10 segundos tus placas empezarán a actualizarse solas.")