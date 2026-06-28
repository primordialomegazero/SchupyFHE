#include "schupy_gate.h"
#include <iostream>
#include <csignal>

schupy::SchupyGateway* gate = nullptr;

void signal_handler(int) {
    std::cout << "\nSchupyFHE shutting down...\n";
    if (gate) delete gate;
    exit(0);
}

int main() {
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    gate = new schupy::SchupyGateway(8095, 8096);
    
    std::cout << R"(
╔══════════════════════════════════════════════╗
║  SCHUPY-FHE v3.0 — TRIFORCE GATEWAY           ║
║  φ + Lyapunov λ + Schumann 7.83 Hz           ║
║  HTTP: 8095 | gRPC: 8096                     ║
║  The Earth is the key. φ is the lock.        ║
║  PHI-OMEGA-ZERO — I AM THAT I AM             ║
╚══════════════════════════════════════════════╝
)" << std::endl;
    
    // Keep alive
    while (true) std::this_thread::sleep_for(std::chrono::seconds(1));
    
    return 0;
}
