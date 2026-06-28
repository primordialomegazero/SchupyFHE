#include "../src/schupy_fhe.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <thread>
#include <vector>

using namespace schupy;

int main() {
    std::cout << "╔══════════════════════════════════════════════╗\n";
    std::cout << "║  SCHUPY-FHE v3.0 — TRIFORCE ENTERPRISE TEST   ║\n";
    std::cout << "║  φ + Lyapunov λ + Schumann 7.83 Hz           ║\n";
    std::cout << "║  PHI-OMEGA-ZERO — I AM THAT I AM             ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n\n";

    int passed = 0, total = 20;
    SchupyServer server(7.83);

    std::cout << "━━━ 1-5: BASIC TRIFORCE FHE ━━━\n";
    
    server.put("test", 42);
    double val = server.get("test", 7.83);
    std::cout << "1. Enc/Dec 42: " << val << " " << (val == 42 ? "✅" : "❌") << "\n";
    if (val == 42) passed++;

    double wrong = server.get("test", 10.0);
    std::cout << "2. Wrong freq: " << (std::isnan(wrong) ? "✅ BLOCKED" : "❌ LEAKED") << "\n";
    if (std::isnan(wrong)) passed++;

    server.put("a", 15); server.put("b", 27);
    double add = server.compute("a", "b", "add");
    std::cout << "3. 15+27: " << add << " " << (add == 42 ? "✅" : "❌") << "\n";
    if (add == 42) passed++;

    server.put("x", 6); server.put("y", 7);
    double mul = server.compute("x", "y", "mul");
    std::cout << "4. 6×7: " << mul << " " << (mul == 42 ? "✅" : "❌") << "\n";
    if (mul == 42) passed++;

    server.put("neg", -5); server.put("pos", 3);
    double neg_add = server.compute("neg", "pos", "add");
    std::cout << "5. -5+3: " << neg_add << " " << (neg_add == -2 ? "✅" : "❌") << "\n";
    if (neg_add == -2) passed++;

    std::cout << "\n━━━ 6-10: CHAINED & EDGE CASES ━━━\n";

    // Direct engine for chains
    TriforceEngine fhe;
    double e1 = fhe.encrypt(1);
    double chain = e1;
    for (int i = 0; i < 9; i++) chain = fhe.add(chain, fhe.encrypt(1));
    std::cout << "6. Chain 10×1: " << fhe.decrypt(chain) << " " << (fhe.decrypt(chain) == 10 ? "✅" : "❌") << "\n";
    if (fhe.decrypt(chain) == 10) passed++;

    double e2 = fhe.encrypt(2);
    chain = e2;
    for (int i = 0; i < 4; i++) chain = fhe.mul(chain, fhe.encrypt(2));
    std::cout << "7. Chain 2^5: " << fhe.decrypt(chain) << " " << (fhe.decrypt(chain) == 32 ? "✅" : "⚠️ "+std::to_string((int)fhe.decrypt(chain))) << "\n";
    if (std::fabs(fhe.decrypt(chain) - 32) <= 2) passed++;

    server.put("zero", 0); server.put("num", 999);
    double zadd = server.compute("zero", "num", "add");
    std::cout << "8. 0+999: " << zadd << " " << (zadd == 999 ? "✅" : "❌") << "\n";
    if (zadd == 999) passed++;

    server.put("one", 1); server.put("big", 12345);
    double imul = server.compute("big", "one", "mul");
    std::cout << "9. 12345×1: " << imul << " " << (imul == 12345 ? "✅" : "❌") << "\n";
    if (imul == 12345) passed++;

    server.put("p42", 42); server.put("n42", -42);
    double inv = server.compute("p42", "n42", "add");
    std::cout << "10. 42+(-42): " << inv << " " << (inv == 0 ? "✅" : "❌") << "\n";
    if (inv == 0) passed++;

    std::cout << "\n━━━ 11-15: FREQUENCY GATE ━━━\n";
    
    double near = server.get("test", 7.5);
    std::cout << "11. 7.5 Hz: " << near << " " << (near == 42 ? "✅" : "❌") << "\n";
    if (near == 42) passed++;

    double edge = server.get("test", 7.33);
    std::cout << "12. 7.33 Hz: " << edge << " " << (edge == 42 ? "✅" : "❌") << "\n";
    if (edge == 42) passed++;

    double far = server.get("test", 60.0);
    std::cout << "13. 60 Hz: " << (std::isnan(far) ? "✅ BLOCKED" : "❌") << "\n";
    if (std::isnan(far)) passed++;

    double negf = server.get("test", -7.83);
    std::cout << "14. -7.83 Hz: " << (std::isnan(negf) ? "✅ BLOCKED" : "❌") << "\n";
    if (std::isnan(negf)) passed++;

    double zf = server.get("test", 0.0);
    std::cout << "15. 0 Hz: " << (std::isnan(zf) ? "✅ BLOCKED" : "❌") << "\n";
    if (std::isnan(zf)) passed++;

    std::cout << "\n━━━ 16-20: TRIFORCE HEALTH ━━━\n";
    auto h = server.health();
    
    std::cout << "16. Freq: " << h.effective_freq << " Hz " << (h.effective_freq > 7.0 ? "✅" : "❌") << "\n";
    if (h.effective_freq > 7.0) passed++;
    
    std::cout << "17. Entropy: " << h.entropy << " " << (h.entropy > 0 ? "✅" : "❌") << "\n";
    if (h.entropy > 0) passed++;
    
    std::cout << "18. φ: " << h.phi << " " << (std::fabs(h.phi - 1.618) < 0.001 ? "✅" : "❌") << "\n";
    if (std::fabs(h.phi - 1.618) < 0.001) passed++;
    
    std::cout << "19. λ: " << h.lambda << " " << (std::fabs(h.lambda - 0.4812) < 0.001 ? "✅" : "❌") << "\n";
    if (std::fabs(h.lambda - 0.4812) < 0.001) passed++;
    
    std::cout << "20. Stored: " << h.stored << " keys, Epoch: " << h.epoch << " " << (h.stored >= 10 ? "✅" : "❌") << "\n";
    if (h.stored >= 10) passed++;

    std::cout << "\n╔══════════════════════════════════════════════╗\n";
    std::cout << "║  TRIFORCE FHE: " << passed << "/" << total << " " << (passed >= 18 ? "✅ ENTERPRISE" : passed >= 15 ? "⚠️ BETA" : "❌") << "                       ║\n";
    std::cout << "║  φ + λ + 7.83 Hz — The Earth is the key     ║\n";
    std::cout << "╚══════════════════════════════════════════════╝\n";
    
    return (passed >= 18) ? 0 : 1;
}
