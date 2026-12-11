// CLI: drones <instancia.json> [--algo bb|geo|sa] [--seed N] [--time S] [--eps E]
//      [--iter N] [--out fichero.json]
#include <ctime>
#include <iostream>
#include "../exact_bb/branch_and_bound.hpp"
#include "../metaheuristic/annealing.hpp"

// Memoria residente pico (KB). VmHWM se reinicia en exec; ru_maxrss hereda la del padre.
static long peakMemoryKb() {
    std::ifstream status("/proc/self/status");
    std::string key;
    while (status >> key) {
        if (key == "VmHWM:") { long kb = 0; status >> kb; return kb; }
        std::getline(status, key);
    }
    return -1;
}

int main(int argc, char** argv) {
    try {
        if (argc < 2) throw std::runtime_error("uso: drones instancia.json --algo bb|geo|sa");
        std::string algo = "sa", out;
        unsigned seed = 1;
        double timeLimit = 30, eps = 0.5;
        int iter = 1500;
        for (int i = 2; i + 1 < argc; i += 2) {
            const std::string k = argv[i], v = argv[i + 1];
            if (k == "--algo") algo = v;
            else if (k == "--seed") seed = static_cast<unsigned>(std::stoul(v));
            else if (k == "--time") timeLimit = std::stod(v);
            else if (k == "--eps") eps = std::stod(v);
            else if (k == "--iter") iter = std::stoi(v);
            else if (k == "--out") out = v;
            else throw std::runtime_error("opción desconocida " + k);
        }
        const std::clock_t start = std::clock();
        const Instance I = loadInstance(argv[1]);
        const Decoder D(I, eps);
        Archive A(eps);
        bool complete = false;
        long long nodes = 0;
        if (algo == "bb") {
            BranchAndBound bb(D, A);
            bb.run(timeLimit);
            complete = !bb.timedOut;
            nodes = bb.nodes;
        } else if (algo == "geo") geoHeuristic(D, A);
        else if (algo == "sa") simulatedAnnealing(D, A, seed, iter);
        else throw std::runtime_error("algoritmo desconocido " + algo);
        const double cpu = static_cast<double>(std::clock() - start) / CLOCKS_PER_SEC;
        const long peakKb = peakMemoryKb();

        std::ostringstream js;
        js.precision(10);
        js << "{\"algo\":\"" << algo << "\",\"n\":" << I.n << ",\"cpu_s\":" << cpu
           << ",\"peak_kb\":" << peakKb << ",\"complete\":" << (complete ? "true" : "false")
           << ",\"nodes\":" << nodes << ",\"front\":[";
        for (size_t i = 0; i < A.all().size(); ++i) {
            const auto& s = A.all()[i];
            js << (i ? "," : "") << "{\"d\":" << s.f.d << ",\"r\":" << s.f.r << ",\"k\":" << s.f.k
               << ",\"order\":[";
            for (size_t j = 0; j < s.order.size(); ++j) js << (j ? "," : "") << s.order[j];
            js << "]}";
        }
        js << "]}";
        if (!out.empty()) {
            std::ofstream file(out);
            if (!(file << js.str() << "\n")) throw std::runtime_error("no se puede escribir " + out);
            std::cout << algo << " n=" << I.n << " cpu=" << cpu << "s mem=" << peakKb
                      << "KB soluciones=" << A.all().size()
                      << (algo == "bb" ? (complete ? " (completo)" : " (límite de tiempo)") : "") << "\n";
        } else std::cout << js.str() << "\n";
        return A.all().empty() ? 2 : 0;
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }
}
