#include "entrada_salida.hpp"
#include "primalidad.hpp"
#include <cuda_runtime.h>

void comprobar(cudaError_t estado, const char* operacion) {
    if (estado != cudaSuccess)
        throw std::runtime_error(std::string(operacion) + ": " + cudaGetErrorString(estado));
}

__global__ void identificar(const int* datos, unsigned char* marcas, std::size_t n) {
    const auto i = static_cast<std::size_t>(blockIdx.x) * blockDim.x + threadIdx.x;
    if (i < n) marcas[i] = es_primo(datos[i]);
}

int main(int argc, char** argv) try {
    argumentos(argc, argv);
    const auto datos = leer(argv[1]);
    Marcas marcas(datos.size());
    cudaDeviceProp gpu{};
    comprobar(cudaSetDevice(0), "Seleccion de GPU");
    comprobar(cudaGetDeviceProperties(&gpu, 0), "Propiedades");
    int* d_datos = nullptr;
    unsigned char* d_marcas = nullptr;
    const auto bytes = datos.size() * sizeof(int);
    const int hilos = 256;
    const auto bloques = (datos.size() + hilos - 1) / hilos;
    if (bloques > static_cast<std::size_t>(gpu.maxGridSize[0]))
        throw std::runtime_error("La entrada excede la dimension de la malla.");
    comprobar(cudaMalloc(&d_datos, bytes), "Reserva entrada");
    comprobar(cudaMalloc(&d_marcas, marcas.size()), "Reserva marcas");
    const auto inicio = Reloj::now();
    comprobar(cudaMemcpy(d_datos, datos.data(), bytes, cudaMemcpyHostToDevice), "Transferencia a GPU");
    identificar<<<static_cast<unsigned>(bloques), hilos>>>(d_datos, d_marcas, datos.size());
    comprobar(cudaGetLastError(), "Lanzamiento");
    comprobar(cudaDeviceSynchronize(), "Ejecucion del kernel");
    comprobar(cudaMemcpy(marcas.data(), d_marcas, marcas.size(), cudaMemcpyDeviceToHost), "Recuperacion");
    const double tiempo = segundos(inicio);
    comprobar(cudaFree(d_marcas), "Liberacion marcas");
    comprobar(cudaFree(d_datos), "Liberacion entrada");
    std::cout << "CUDA | " << gpu.name << " | " << gpu.multiProcessorCount << " SM | "
              << bloques << " bloques de " << hilos << " hilos\n";
    resultados(datos, marcas, argv[2], argc == 4, tiempo);
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
