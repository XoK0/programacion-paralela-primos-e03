#include "entrada_salida.hpp"
#include "primalidad.hpp"
#include <omp.h>

int main(int argc, char** argv) try {
    argumentos(argc, argv);
    const auto datos = leer(argv[1]);
    Marcas marcas(datos.size());
    const auto n = static_cast<long long>(datos.size());
    // El lanzador configura OMP_NUM_THREADS segun los nucleos fisicos.
    if (!std::getenv("OMP_NUM_THREADS"))
        throw std::runtime_error("Defina OMP_NUM_THREADS = max(4, nucleos fisicos).");
    omp_set_dynamic(0);
    int hilos = 0;
    const auto inicio = Reloj::now();
    #pragma omp parallel
    {
        #pragma omp master
        hilos = omp_get_num_threads();
        #pragma omp for schedule(static)
        for (long long i = 0; i < n; ++i)
            marcas[i] = es_primo(datos[i]);
    }
    const double tiempo = segundos(inicio);
    std::cout << "OpenMP | " << hilos << " hilos\n";
    resultados(datos, marcas, argv[2], argc == 4, tiempo);
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
