#include "entrada_salida.hpp"
#include "primalidad.hpp"

int main(int argc, char** argv) try {
    argumentos(argc, argv);
    const auto datos = leer(argv[1]);
    Marcas marcas(datos.size());
    const auto inicio = Reloj::now();
    for (std::size_t i = 0; i < datos.size(); ++i)
        marcas[i] = es_primo(datos[i]);
    const double tiempo = segundos(inicio);
    std::cout << "Secuencial | 1 hilo\n";
    resultados(datos, marcas, argv[2], argc == 4, tiempo);
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
