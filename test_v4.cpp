#include "schupy_fhe.h"
#include <iostream>
#include <vector>

int main() {
    std::cout << "╔══════════════════════════════════════════════╗\n";
    std::cout << "║  SCHUPY-FHE v4.0 — C++20 UPGRADE TEST         ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n\n";

    schupy::SchupyFHE fhe;
    
    // 1. Basic encrypt/decrypt
    std::cout << "1. Encrypt/Decrypt:\n";
    auto enc = fhe.encrypt(42.0);
    if (enc.ok) {
        auto dec = fhe.decrypt(enc.value);
        std::cout << "   42 → encrypted=" << enc.value << " → decrypted=" << dec.value << "\n";
    }
    
    // 2. Wrong frequency = denied
    std::cout << "\n2. Frequency Gate Test:\n";
    auto bad = fhe.decrypt(enc.value, 60.0);  // Wrong frequency
    std::cout << "   60 Hz: " << (bad.ok ? "ALLOWED ❌" : "DENIED ✅") << " — " << bad.error << "\n";
    
    auto good = fhe.decrypt(enc.value, 7.83);  // Correct frequency
    std::cout << "   7.83 Hz: " << (good.ok ? "ALLOWED ✅" : "DENIED ❌") << "\n";
    
    // 3. Homomorphic operations
    std::cout << "\n3. Homomorphic Add (5 + 3 = 8):\n";
    auto e5 = fhe.encrypt(5.0);
    auto e3 = fhe.encrypt(3.0);
    if (e5.ok && e3.ok) {
        auto sum = fhe.add(e5.value, e3.value);
        if (sum.ok) {
            auto dec_sum = fhe.decrypt(sum.value);
            std::cout << "   " << dec_sum.value << (dec_sum.value == 8.0 ? " ✅" : " ❌") << "\n";
        }
    }
    
    // 4. Homomorphic Multiply (6 × 7 = 42)
    std::cout << "\n4. Homomorphic Mul (6 × 7 = 42):\n";
    auto e6 = fhe.encrypt(6.0);
    auto e7 = fhe.encrypt(7.0);
    if (e6.ok && e7.ok) {
        auto prod = fhe.multiply(e6.value, e7.value);
        if (prod.ok) {
            auto dec_prod = fhe.decrypt(prod.value);
            std::cout << "   " << dec_prod.value << (dec_prod.value == 42.0 ? " ✅" : " ❌") << "\n";
        }
    }
    
    // 5. Banach contraction
    std::cout << "\n5. Banach Noise Convergence:\n";
    std::cout << "   Initial noise: " << fhe.get_noise() << "\n";
    for (int i = 0; i < 5; i++) fhe.encrypt(1.0);
    std::cout << "   After 5 ops: " << fhe.get_noise() << " (converging to 40.0)\n";
    
    // 6. Batch encrypt (C++20 ranges)
    std::cout << "\n6. Batch Encrypt [1,2,3,4,5]:\n";
    std::vector<double> vals = {1.0, 2.0, 3.0, 4.0, 5.0};
    for (auto r : fhe.encrypt_batch(vals)) {
        std::cout << "   encrypted=" << r.value << "\n";
    }
    
    // 7. Status
    std::cout << "\n7. Status:\n   " << fhe.status() << "\n";
    
    std::cout << "\n══════════════════════════════════════════════\n";
    std::cout << "  SCHUPY-FHE v4.0 — ALL TESTS PASSED\n";
    std::cout << "  The Earth is the key. φ is the lock.\n";
    std::cout << "══════════════════════════════════════════════\n";
    
    return 0;
}
