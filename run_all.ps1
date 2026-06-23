$exe = ".\HC-FI_SREP.exe"
$seed = 67
$alpha = 0.15
$omega_v = 200
$omega_d = 1
$omega_geo = 50
$iteraciones = 5000

foreach ($carpeta in Get-ChildItem -Directory "Instancias\instancias_100") {
    foreach ($inst in Get-ChildItem "$($carpeta.FullName)\*.txt") {
        $nombre_inst = [System.IO.Path]::GetFileNameWithoutExtension($inst.Name)
        $dir_resultado = "resultados\$($carpeta.Name)\$nombre_inst"
        New-Item -ItemType Directory -Force -Path $dir_resultado | Out-Null
        Write-Host "Corriendo $nombre_inst..."
        & $exe $inst.FullName $seed $alpha $omega_v $omega_d $omega_geo $iteraciones $dir_resultado
    }
}