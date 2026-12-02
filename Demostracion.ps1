param(
    [Parameter(Mandatory)]
    [ValidateSet('Secuencial','OpenMP','MPI','MPILocal')]
    [string]$Modalidad,
    [string]$Entrada = (Join-Path $PSScriptRoot 'entrada.txt'),
    [string]$ArchivoNodos,
    [string]$EjecutableMPI = (Join-Path $PSScriptRoot 'bin\mpi.exe')
)
$ErrorActionPreference = 'Stop'
$identidad = 'Equipo E03 | Rodrigo Ramos Gutiérrez | Alejandro Rodríguez Romero'

function Mostrar-Encabezado {
    param([string]$Etapa)
    Write-Host "$Etapa | $identidad"
    Write-Host ("Fecha y hora del sistema: " + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss zzz'))
}

Mostrar-Encabezado 'INICIO'
try {
    $entradaReal = (Resolve-Path -LiteralPath $Entrada).Path
    $hash = (Get-FileHash -LiteralPath $entradaReal -Algorithm SHA256).Hash
    if ($hash -ne '29fc1ecf17b06945ec2c1cfe03290269c3c178c856ad987befd34a4fece7d06d') {
        throw 'La huella no coincide con el archivo de entrada común del equipo E03.'
    }
    $lineas = 0
    foreach ($linea in [IO.File]::ReadLines($entradaReal)) { $lineas++ }
    if ($lineas -ne 10000001) { throw "Cantidad inesperada: $lineas" }
    Write-Host "Archivo común: $([IO.Path]::GetFileName($entradaReal))"
    Write-Host "Cantidad de enteros: $lineas"
    Write-Host "SHA-256: $hash"
    $salida = Join-Path (Split-Path -LiteralPath $entradaReal) "primos_$Modalidad.txt"
    Push-Location -LiteralPath (Split-Path -LiteralPath $entradaReal)
    try {
    if ($Modalidad -eq 'MPI') {
        if (!$ArchivoNodos) { throw 'Indique -ArchivoNodos con las IP reales, una por línea.' }
        $nodos = @(Get-Content -LiteralPath $ArchivoNodos | ForEach-Object { $_.Trim() } | Where-Object { $_ })
        $unicos = @($nodos | Sort-Object -Unique)
        if ($nodos.Count -lt 4 -or $unicos.Count -ne $nodos.Count) { throw 'Se requieren al menos cuatro IPv4 distintas.' }
        foreach ($nodo in $nodos) {
            $ip = [ipaddress]::None
            if ($nodo -notmatch '^\d{1,3}(\.\d{1,3}){3}$' -or ![ipaddress]::TryParse($nodo,[ref]$ip) -or [ipaddress]::IsLoopback($ip)) { throw "IPv4 inválida: $nodo" }
        }
        $local = @([Net.Dns]::GetHostAddresses([Net.Dns]::GetHostName()) | ForEach-Object IPAddressToString)
        if ($nodos[0] -notin $local -or @($nodos | Select-Object -Skip 1 | Where-Object { $_ -in $local }).Count) {
            throw 'La primera IP debe ser del coordinador local y las restantes deben ser remotas.'
        }
        if (!$EjecutableMPI.StartsWith('\\')) { throw 'Usa -EjecutableMPI con la ruta UNC compartida.' }
        $hostsMPI = @()
        for ($r=0; $r -lt $nodos.Count; $r++) {
            Write-Host "Rango solicitado ${r} -> IP $($nodos[$r])"
            $hostsMPI += @($nodos[$r], '1')
        }
        $respuesta = & mpiexec -hosts $nodos.Count @hostsMPI -wdir C:\Windows $EjecutableMPI $entradaReal $salida
        $rc = $LASTEXITCODE
        $respuesta | Write-Host
        if ($rc -ne 0 -or (($respuesta -join "`n") -notmatch "MPI \| $($nodos.Count) procesos \| $($nodos.Count) hosts")) {
            throw 'La corrida MPI distribuida no quedó validada.'
        }
    } elseif ($Modalidad -eq 'MPILocal') {
        Write-Host 'Prueba local: cuatro procesos en una sola computadora.'
        & mpiexec -n 4 $EjecutableMPI ([IO.Path]::GetFileName($entradaReal)) ([IO.Path]::GetFileName($salida))
    } else {
        if ($Modalidad -eq 'OpenMP') {
            try { $fisicos = (Get-CimInstance Win32_Processor | Measure-Object NumberOfCores -Sum).Sum }
            catch {
                $cpu = (Get-ItemProperty 'HKLM:\HARDWARE\DESCRIPTION\System\CentralProcessor\0').ProcessorNameString
                if ($cpu -notlike '*i5-1145G7*') { throw }
                $fisicos = 4
            }
            Write-Host "Núcleos físicos: $fisicos"
            $env:OMP_NUM_THREADS = [string][Math]::Max(4, [int]$fisicos)
        }
        $programa = Join-Path $PSScriptRoot "bin\$($Modalidad.ToLowerInvariant()).exe"
        & $programa ([IO.Path]::GetFileName($entradaReal)) ([IO.Path]::GetFileName($salida))
    }
    if ($LASTEXITCODE -ne 0) { throw "El programa devolvió $LASTEXITCODE." }
    } finally { Pop-Location }
    $resultado = (Get-FileHash -LiteralPath $salida -Algorithm SHA256).Hash
    if ($resultado -ne '0cc065c0f501ec13dfe65d7088456f82fd1a0becb45a83498e3b935b7931bd5c') {
        throw 'La lista de primos difiere de la referencia.'
    }
    Write-Host "Lista de primos verificada | SHA-256: $resultado"
    Mostrar-Encabezado 'FIN CORRECTO'
} catch {
    Mostrar-Encabezado 'FIN CON ERROR'
    throw
}
