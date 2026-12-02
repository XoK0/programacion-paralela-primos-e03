#include "entrada_salida.hpp"
#include "primalidad.hpp"
#include <mpi.h>
#include <limits>
#include <set>

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rango, procesos;
    MPI_Comm_rank(MPI_COMM_WORLD, &rango);
    MPI_Comm_size(MPI_COMM_WORLD, &procesos);
    try {
        if (procesos < 2) throw std::runtime_error("MPI requiere un coordinador y al menos un trabajador.");
        std::vector<int> datos;
        int n = 0;
        if (rango == 0) {
            argumentos(argc, argv);
            datos = leer(argv[1]);
            if (datos.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
                throw std::runtime_error("La entrada excede el limite de MPI_Scatterv.");
            n = static_cast<int>(datos.size());
        }
        MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);
        std::vector<int> cuentas(procesos), offsets(procesos);
        const int trabajadores = procesos - 1;
        for (int r = 1; r < procesos; ++r) {
            cuentas[r] = n / trabajadores + (r <= n % trabajadores);
            offsets[r] = offsets[r-1] + cuentas[r-1];
        }
        std::vector<int> bloque(cuentas[rango]);
        Marcas marcas(cuentas[rango]), global(rango == 0 ? n : 0);
        char nombre[MPI_MAX_PROCESSOR_NAME] = {};
        int longitud;
        MPI_Get_processor_name(nombre, &longitud);
        std::vector<char> nombres(rango == 0 ? procesos * MPI_MAX_PROCESSOR_NAME : 0);
        MPI_Gather(nombre, MPI_MAX_PROCESSOR_NAME, MPI_CHAR, nombres.data(),
                   MPI_MAX_PROCESSOR_NAME, MPI_CHAR, 0, MPI_COMM_WORLD);
        MPI_Barrier(MPI_COMM_WORLD);
        const double inicio = MPI_Wtime();
        MPI_Scatterv(datos.data(), cuentas.data(), offsets.data(), MPI_INT,
                     bloque.data(), cuentas[rango], MPI_INT, 0, MPI_COMM_WORLD);
        for (int i = 0; i < cuentas[rango]; ++i) marcas[i] = es_primo(bloque[i]);
        MPI_Gatherv(marcas.data(), cuentas[rango], MPI_UNSIGNED_CHAR, global.data(),
                    cuentas.data(), offsets.data(), MPI_UNSIGNED_CHAR, 0, MPI_COMM_WORLD);
        const double parcial = MPI_Wtime() - inicio;
        double tiempo = 0;
        MPI_Reduce(&parcial, &tiempo, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
        if (rango == 0) {
            std::set<std::string> hosts;
            for (int r = 0; r < procesos; ++r) {
                const std::string host(nombres.data() + r * MPI_MAX_PROCESSOR_NAME);
                hosts.insert(host);
                std::cout << "Rango " << r << " | " << host << " | elementos " << cuentas[r] << '\n';
            }
            std::cout << "MPI | " << procesos << " procesos | " << hosts.size() << " hosts\n";
            if (hosts.size() != static_cast<std::size_t>(procesos) || hosts.size() < 4)
                std::cout << "PRUEBA FUNCIONAL: topologia distinta a la de entrega.\n";
            resultados(datos, global, argv[2], argc == 4, tiempo);
        }
        MPI_Finalize();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Rango " << rango << ": " << e.what() << '\n';
        MPI_Abort(MPI_COMM_WORLD, 1);
        return 1;
    }
}
