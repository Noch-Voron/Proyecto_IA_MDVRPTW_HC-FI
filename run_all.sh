#!/bin/bash
EXE="./HC-FI_SREP"
SEED=67
ALPHA=0.15
OMEGA_V=200
OMEGA_D=1
OMEGA_GEO=50
ITER=5000

for carpeta in Instancias/*/; do
    nombre_carpeta=$(basename "$carpeta")
    for inst in "$carpeta"*.txt; do
        nombre_inst=$(basename "$inst" .txt)
        dir_resultado="resultados/$nombre_carpeta/$nombre_inst"
        mkdir -p "$dir_resultado"
        echo "Corriendo $nombre_inst..."
        $EXE "$inst" $SEED $ALPHA $OMEGA_V $OMEGA_D $OMEGA_GEO $ITER "$dir_resultado"
    done
done