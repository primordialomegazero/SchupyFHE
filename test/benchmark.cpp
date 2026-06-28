#include "../src/schupy_fhe.h"
#include <iostream>
#include <iomanip>
#include <chrono>
#include <atomic>
#include <thread>
#include <vector>

int main() {
    std::cout << "╔══════════════════════════════════════════════╗\n";
    std::cout << "║  SCHUPY-FHE — RAW FHE BENCHMARK               ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n\n";

    // Single-threaded benchmark
    schupy::TriforceEngine fhe;
    auto start = std::chrono::high_resolution_clock::now();
    
    const int ITERS = 1000000;
    volatile double check = 0;
    for (int i = 0; i < ITERS; i++) {
        double e1 = fhe.encrypt_client(i);
        double e2 = fhe.encrypt_client(1);
        double sum = fhe.add(e1, e2);
        check += fhe.decrypt(sum);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    double tps = (ITERS * 1000.0) / ms;
    
    std::cout << "Single-threaded:\n";
    std::cout << "  Iterations: " << ITERS << "\n";
    std::cout << "  Duration: " << ms << "ms\n";
    std::cout << "  TPS: " << std::fixed << std::setprecision(0) << tps << " ops/sec\n";
    std::cout << "  Check: " << check << "\n\n";

    // Multi-threaded benchmark
    const int THREADS = 12;
    const int PER_THREAD = ITERS / THREADS;
    std::atomic<uint64_t> total_ops{0};
    
    auto t_start = std::chrono::high_resolution_clock::now();
    std::vector<std::thread> threads;
    
    for (int t = 0; t < THREADS; t++) {
        threads.emplace_back([&]() {
            schupy::TriforceEngine local_fhe;
            for (int i = 0; i < PER_THREAD; i++) {
                double e1 = local_fhe.encrypt_client(i);
                double e2 = local_fhe.encrypt_client(1);
                double sum = local_fhe.add(e1, e2);
                local_fhe.decrypt(sum);
                total_ops++;
            }
        });
    }
    for (auto& t : threads) t.join();
    
    auto t_end = std::chrono::high_resolution_clock::now();
    auto t_ms = std::chrono::duration_cast<std::chrono::milliseconds>(t_end - t_start).count();
    double mt_tps = (total_ops.load() * 1000.0) / t_ms;
    
    std::cout << "Multi-threaded (" << THREADS << " threads):\n";
    std::cout << "  Total ops: " << total_ops.load() << "\n";
    std::cout << "  Duration: " << t_ms << "ms\n";
    std::cout << "  TPS: " << std::fixed << std::setprecision(0) << mt_tps << " ops/sec\n";

    return 0;
}
