#include <charconv>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <omp.h>
#include <vector>

// SplitMix64 por indice: cada posicion se reproduce con cualquier numero de hilos.
int valor(int i) {
    constexpr int bordes[] = {0, 1, 2, 2, 3, 4, 9, 25, 49, 997 * 997, 999983, 1000000};
    if (i < 12) return bordes[i];
    std::uint64_t x = 20261201ULL + (i + 1ULL) * 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return static_cast<int>((x ^ (x >> 31)) % 1000001ULL);
}

int main(int argc, char** argv) {
    if (argc != 2) { std::cerr << "Uso: generar entrada.txt\n"; return 1; }
    std::vector<int> datos(10000001);
    int hilos = 0;
    #pragma omp parallel
    {
        #pragma omp master
        hilos = omp_get_num_threads();
        #pragma omp for schedule(static)
        for (int i = 0; i < 10000001; ++i) datos[i] = valor(i);
    }
    std::ofstream archivo(argv[1], std::ios::binary);
    for (int n : datos) archivo << n << '\n';
    archivo.close();
    if (!archivo) { std::cerr << "Fallo de escritura.\n"; return 1; }
    std::cout << "Archivo generado: " << datos.size() << " enteros, " << hilos << " hilos.\n";
}
