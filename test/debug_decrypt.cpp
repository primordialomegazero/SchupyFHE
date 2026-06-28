#include "../src/schupy_fhe.h"
#include <iostream>
#include <iomanip>

int main() {
    schupy::TriforceEngine fhe;
    
    std::cout << "=== ENCRYPT/DECRYPT ACCURACY ===\n";
    for (int i = 0; i < 10; i++) {
        double e = fhe.encrypt(42);
        double d = fhe.decrypt(e);
        std::cout << "  #" << i << ": Enc=" << std::fixed << std::setprecision(4) << e 
                  << " Dec=" << d << " " << (d == 42 ? "✅" : "❌") << "\n";
    }
    
    std::cout << "\n=== SPREAD TEST (100 encrypts of 42) ===\n";
    double min_e = 1e9, max_e = -1e9;
    for (int i = 0; i < 100; i++) {
        double e = fhe.encrypt(42);
        if (e < min_e) min_e = e;
        if (e > max_e) max_e = e;
    }
    std::cout << "  Min: " << min_e << "\n";
    std::cout << "  Max: " << max_e << "\n";
    std::cout << "  Spread: " << (max_e - min_e) << "\n";
    std::cout << "  " << ((max_e - min_e) > 0.001 ? "✅ HIGH VARIANCE" : "❌ DETERMINISTIC") << "\n";
    
    return 0;
}
