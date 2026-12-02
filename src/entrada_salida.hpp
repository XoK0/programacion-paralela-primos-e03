#pragma once
#include <algorithm>
#include <charconv>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using Reloj = std::chrono::steady_clock;
using Marcas = std::vector<unsigned char>;
inline double segundos(Reloj::time_point inicio) {
    return std::chrono::duration<double>(Reloj::now() - inicio).count();
}

inline std::vector<int> leer(const char* ruta) {
    std::ifstream archivo(ruta);
    if (!archivo) throw std::runtime_error("No se pudo abrir la entrada.");
    std::vector<int> datos;
    datos.reserve(10000001);
    std::string token;
    while (archivo >> token) {
        int n = 0;
        const auto fin = token.data() + token.size();
        const auto r = std::from_chars(token.data(), fin, n);
        if (r.ec != std::errc{} || r.ptr != fin || n < 0 || n > 1000000)
            throw std::runtime_error("Se esperaba un entero de 0 a 1000000.");
        datos.push_back(n);
    }
    if (archivo.bad() || datos.empty()) throw std::runtime_error("Entrada vacia o incompleta.");
    return datos;
}

inline void argumentos(int argc, char** argv) {
    if ((argc != 3 && argc != 4) || (argc == 4 && std::string(argv[3]) != "--todos"))
        throw std::runtime_error("Uso: programa entrada.txt primos.txt [--todos]");
    namespace fs = std::filesystem;
    if (fs::exists(argv[2]) && fs::equivalent(argv[1], argv[2]))
        throw std::runtime_error("Entrada y salida deben ser archivos distintos.");
}

inline void resultados(const std::vector<int>& datos, const Marcas& marcas,
                       const char* salida, bool todos, double tiempo) {
    std::ofstream lista(salida, std::ios::binary);
    if (!lista) throw std::runtime_error("No se pudo crear la lista de primos.");
    std::size_t total = 0;
    std::cout << "Primeras ocurrencias:";
    for (std::size_t i = 0; i < datos.size(); ++i) {
        if (!marcas[i]) continue;
        if (total < 8) std::cout << ' ' << datos[i];
        if (todos && total == 8) std::cout << "\nOcurrencias restantes:";
        if (todos && total >= 8) std::cout << ' ' << datos[i];
        lista << datos[i] << '\n';
        ++total;
    }
    lista.close();
    if (!lista) throw std::runtime_error("Error al escribir la lista de primos.");
    std::cout << "\nDatos: " << datos.size() << "\nPrimos encontrados: " << total
              << "\nPorcentaje: " << std::fixed << std::setprecision(6)
              << 100.0 * total / datos.size() << " %\n"
              << "Tiempo de identificacion: " << std::setprecision(9) << tiempo << " s\n"
              << "Lista completa: " << salida << '\n';
}
