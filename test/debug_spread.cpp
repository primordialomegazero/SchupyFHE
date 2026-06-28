#include "../src/schupy_fhe.h"
#include <iostream>
#include <iomanip>

int main() {
    schupy::TriforceEngine fhe;
    
    std::cout << "=== FIRST 5 ENCRYPTIONS OF 42 ===\n";
    for (int i = 0; i < 5; i++) {
        double e = fhe.encrypt(42);
        std::cout << "  Enc #" << i << ": " << std::fixed << std::setprecision(15) << e << "\n";
    }
    
    std::cout << "\n=== FIRST 5 ENCRYPTIONS OF 0 ===\n";
    schupy::TriforceEngine fhe2;
    for (int i = 0; i < 5; i++) {
        double e = fhe2.encrypt(0);
        std::cout << "  Enc #" << i << ": " << std::fixed << std::setprecision(15) << e << "\n";
    }
    
    std::cout << "\n=== ENCRYPTION TIMING ===\n";
    schupy::TriforceEngine fhe3;
    auto t1 = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < 100; i++) fhe3.encrypt(42);
    auto t2 = std::chrono::high_resolution_clock::now();
    auto us = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
    std::cout << "  100 encrypts in " << us << "μs (" << us/100.0 << "μs each)\n";
    
    return 0;
}
