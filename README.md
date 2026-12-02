# Detección de números primos en cuatro modalidades

Trabajo final de Programación Paralela · Equipo E03 · CUTonalá

El programa lee enteros de 0 a 1,000,000 y conserva las ocurrencias primas en el orden original, incluidas las repetidas. El generador OpenMP escribe 10,000,001 enteros en texto plano, uno por línea. El algoritmo prueba los divisores impares hasta la raíz cuadrada después de resolver los casos de 0, 1, 2 y los pares.

| Modalidad | Código |
|---|---|
| Secuencial | [secuencial.cpp](src/secuencial.cpp) |
| OpenMP | [openmp.cpp](src/openmp.cpp) |
| MPI | [mpi.cpp](src/mpi.cpp) |
| CUDA | [cuda.cu](src/cuda.cu) |

## Windows con GCC y OpenMP

Ejecutar en PowerShell desde la raíz. El equipo de referencia tiene cuatro núcleos físicos. En otro equipo, ajustar OMP_NUM_THREADS al mayor de cuatro y su número de núcleos físicos.

```powershell
g++ -O3 -std=c++17 -fopenmp src/generar.cpp -o generar.exe
g++ -O3 -std=c++17 src/secuencial.cpp -o secuencial.exe
g++ -O3 -std=c++17 -fopenmp src/openmp.cpp -o openmp.exe
$env:OMP_NUM_THREADS = '4'
.\generar.exe entrada.txt
.\secuencial.exe entrada.txt primos_seq.txt
.\openmp.exe entrada.txt primos_omp.txt
Get-FileHash entrada.txt,primos_seq.txt,primos_omp.txt
```

La consola presenta las primeras ocho ocurrencias, el total, el porcentaje y el tiempo. El segundo argumento recibe la lista completa. Añadir `--todos` para mostrar también toda la lista en la consola. Esta impresión se realiza después de detener el cronómetro.

## MPI

En la consola x64 de desarrollo de Visual Studio, con el SDK y el runtime de MS-MPI instalados:

```bat
cl /nologo /EHsc /std:c++17 /O2 /MT /I"%MSMPI_INC%." src\mpi.cpp /Fe:mpi.exe /link "%MSMPI_LIB64%msmpi.lib"
mpiexec -n 4 mpi.exe entrada.txt primos_mpi.txt
```

Ese comando prueba cuatro procesos en la máquina actual. Para la corrida en red, configurar el servicio de lanzamiento en los cuatro equipos y utilizar una carpeta compartida con el ejecutable. El proceso 0 necesita lectura de la entrada y escritura de la salida. Sustituir los nombres de ejemplo y la ruta por los del laboratorio:

```bat
mpiexec -hosts 4 MAESTRO 1 NODO1 1 NODO2 1 NODO3 1 -wdir C:\Windows \\MAESTRO\Primos\mpi.exe \\MAESTRO\Primos\entrada.txt \\MAESTRO\Primos\primos_mpi.txt
```

El coordinador, rango 0, lee y distribuye el arreglo y recibe las marcas. Identifica cero elementos. Los otros tres equipos identifican todos los elementos. El programa imprime el nombre, rango y carga de cada nodo. En Linux se puede compilar con `mpicxx -O3 -std=c++17 src/mpi.cpp -o mpi` y usar el lanzador y la lista de hosts del clúster.

## CUDA

Abrir [el cuaderno en Colab](https://colab.research.google.com/github/XoK0/programacion-paralela-primos-e03/blob/main/Primos_CUDA.ipynb), seleccionar una GPU gratuita y ejecutar todas las celdas. El cuaderno compila el código, regenera el mismo archivo, comprueba su SHA-256 y ejecuta tres repeticiones. Para un equipo NVIDIA con el toolkit instalado, desde una terminal compatible:

```sh
nvcc -O3 -std=c++17 -arch=native src/cuda.cu -o primos_cuda
./primos_cuda entrada.txt primos_gpu.txt
```

## Verificación y medición

Entrada SHA-256: `29fc1ecf17b06945ec2c1cfe03290269c3c178c856ad987befd34a4fece7d06d`.

Lista esperada SHA-256: `0cc065c0f501ec13dfe65d7088456f82fd1a0becb45a83498e3b935b7931bd5c`. Contiene 785,051 ocurrencias (7.850509 %). Se conservan los saltos de línea LF para que la huella coincida entre Windows y Linux.

Se mide desde el arreglo cargado en memoria principal hasta que las marcas están disponibles en esa memoria. En MPI se incluyen reparto y recuperación y se toma el máximo entre rangos. En CUDA se incluyen las dos transferencias y el kernel sincronizado. Generación, lectura, reservas previas, recuento de marcas, escritura e impresión quedan fuera. Para comparar repeticiones, usar la mediana de cada modalidad.


## Preparación de las demostraciones

`Demostracion.ps1` muestra el equipo y los nombres al inicio y al final, imprime el SHA-256 y el conteo de la entrada común, y comprueba la lista completa al terminar. Para usarlo, coloca los ejecutables de Windows en `bin/` con los nombres `secuencial.exe`, `openmp.exe` y `mpi.exe`. Usa `-Modalidad Secuencial`, `-Modalidad OpenMP` o `-Modalidad MPILocal`. El modo `MPI` requiere `-ArchivoNodos` con cuatro IPv4 reales (coordinador primero) y `-EjecutableMPI` con la ruta UNC compartida. CUDA se demuestra con el cuaderno actualizado.
