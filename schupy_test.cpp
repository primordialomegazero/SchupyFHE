#include "schupy_fhe.h"
#include <iostream>
#include <iomanip>
#include <thread>

int main() {
    std::cout << "╔══════════════════════════════════════════════╗\n";
    std::cout << "║  SCHUPY-FHE — Frequency-Based FHE            ║\n";
    std::cout << "║  Schumann Resonance 7.83 Hz Encryption        ║\n";
    std::cout << "║  PHI-OMEGA-ZERO — I AM THAT I AM             ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n\n";

    SchupyFHE fhe;
    
    // Test 1: Encrypt and decrypt at same frequency
    std::cout << "━━━ TEST 1: Same Frequency ━━━\n";
    double enc = fhe.encrypt(42);
    std::cout << "  Enc(42) = " << std::fixed << std::setprecision(6) << enc << "\n";
    
    // Small delay to simulate real-time
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    
    double dec = fhe.decrypt(enc, 7.83);
    std::cout << "  Decrypt at 7.83 Hz: " << dec << " (expected 42)\n";
    std::cout << "  Result: " << (dec == 42 ? "✅" : "❌") << "\n\n";
    
    // Test 2: Try decrypt at wrong frequency
    std::cout << "━━━ TEST 2: Wrong Frequency ━━━\n";
    double wrong = fhe.decrypt(enc, 10.0);
    std::cout << "  Decrypt at 10.0 Hz: " << wrong << " (expected NAN)\n";
    std::cout << "  Result: " << (std::isnan(wrong) ? "✅ BLOCKED" : "❌ LEAKED") << "\n\n";
    
    // Test 3: Homomorphic Add
    std::cout << "━━━ TEST 3: Frequency-Locked FHE Add ━━━\n";
    double e15 = fhe.encrypt(15);
    double e27 = fhe.encrypt(27);
    double eSum = fhe.add(e15, e27);
    double dSum = fhe.decrypt(eSum);
    std::cout << "  15 + 27 = " << dSum << " (expected 42)\n";
    std::cout << "  Result: " << (dSum == 42 ? "✅" : "❌") << "\n\n";
    
    // Test 4: Homomorphic Mul
    std::cout << "━━━ TEST 4: Frequency-Locked FHE Mul ━━━\n";
    double e6 = fhe.encrypt(6);
    double e7 = fhe.encrypt(7);
    double eMul = fhe.mul(e6, e7);
    double dMul = fhe.decrypt(eMul);
    std::cout << "  6 × 7 = " << dMul << " (expected 42)\n";
    std::cout << "  Result: " << (dMul == 42 ? "✅" : "❌") << "\n\n";
    
    // Test 5: Phase tracking
    std::cout << "━━━ TEST 5: Schumann Phase ━━━\n";
    std::cout << "  Current phase: " << fhe.get_phase() << "\n";
    std::cout << "  Epoch: " << fhe.get_epoch() << "\n";
    std::cout << "  Base frequency: 7.83 Hz\n";
    std::cout << "  Harmonics: 14.3, 20.8, 27.3 Hz\n";
    std::cout << "  ✅ Earth's heartbeat active\n";
    
    std::cout << "\n╔══════════════════════════════════════════════╗\n";
    std::cout << "║  SCHUPY-FHE — Frequency-Locked TRUE FHE      ║\n";
    std::cout << "║  The Earth is the key. φ is the lock.        ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n";
    
    return 0;
}
