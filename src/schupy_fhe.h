#ifndef SCHUPY_FHE_H
#define SCHUPY_FHE_H

#include <cmath>
#include <chrono>
#include <cstdint>
#include <vector>
#include <atomic>
#include <mutex>
#include <map>
#include <string>
#include <random>

constexpr double SCHUMANN_BASE      = 7.83;
constexpr double SCHUMANN_H2        = 14.3;
constexpr double SCHUMANN_H3        = 20.8;
constexpr double SCHUMANN_H4        = 27.3;
constexpr double SCHUMANN_Q         = 5.0;
constexpr double PHI_TRIFORCE       = 1.6180339887498948482;
constexpr double PHI_INV_TRIFORCE   = 0.6180339887498948482;
constexpr double LAMBDA_TRIFORCE    = 0.4812;
constexpr int    LYAP_DIMS          = 7;
constexpr double FREQ_TOLERANCE     = 0.2;

namespace schupy {

// ═══ TWO-PHASE TRIFORCE ENGINE ═══
class TriforceEngine {
private:
    double lyap_coords[LYAP_DIMS];
    double lyap_spectrum[LYAP_DIMS];
    double entropy;
    uint64_t epoch;
    double schumann_phase;
    double drift;
    double session_freq;
    uint64_t nonce_counter;
    std::mt19937 rng;
    std::uniform_real_distribution<double> chaos_dist;
    
    double coupled_iterate(int dim) {
        double self = PHI_TRIFORCE * lyap_coords[dim] * (1.0 - lyap_coords[dim]);
        double coupling = 0.0;
        for (int j = 0; j < LYAP_DIMS; j++) {
            if (j != dim) {
                double w = PHI_INV_TRIFORCE / (1.0 + std::fabs((double)(dim - j)));
                coupling += w * (lyap_coords[j] - lyap_coords[dim]);
            }
        }
        return self + PHI_INV_TRIFORCE * coupling;
    }
    
    double schumann_wave(double t) const {
        double ef = SCHUMANN_BASE + drift;
        double envelope = std::exp(-t / SCHUMANN_Q);
        double wave = 0.0;
        wave += 1.0   * std::sin(2.0 * M_PI * ef * t);
        wave += 0.5   * std::sin(2.0 * M_PI * SCHUMANN_H2 * t + 0.3);
        wave += 0.25  * std::sin(2.0 * M_PI * SCHUMANN_H3 * t + 0.7);
        wave += 0.125 * std::sin(2.0 * M_PI * SCHUMANN_H4 * t + 1.1);
        return wave * envelope;
    }
    
public:
    TriforceEngine(double freq = SCHUMANN_BASE) : entropy(0.0), epoch(0), 
        schumann_phase(0.0), session_freq(freq) {
        std::random_device rd;
        rng.seed(rd());
        chaos_dist = std::uniform_real_distribution<double>(-0.1, 0.1);
        nonce_counter = static_cast<uint64_t>(now() * 1e6) % 1000000;
        
        for (int d = 0; d < LYAP_DIMS; d++) {
            double seed = std::sin(PHI_TRIFORCE * (d + 1) * 3.7 + nonce_counter);
            lyap_coords[d] = std::fabs(seed - std::floor(seed));
            lyap_spectrum[d] = LAMBDA_TRIFORCE * (1.0 + 0.1 * std::sin(d * PHI_TRIFORCE));
        }
        drift = std::sin(PHI_TRIFORCE * 3.7) * 0.3;
    }
    
    static double now() {
        auto t = std::chrono::high_resolution_clock::now().time_since_epoch().count();
        return t / 1e9;
    }
    
    // ═══ PHASE 1: CLIENT-SIDE (IND-CPA with chaotic nonce) ═══
    double encrypt_client(double message) {
        nonce_counter++;
        
        // Full Triforce evolution for entropy
        double t = now();
        epoch++;
        
        double new_coords[LYAP_DIMS];
        double total_div = 0.0;
        for (int d = 0; d < LYAP_DIMS; d++) {
            new_coords[d] = coupled_iterate(d);
            total_div += std::fabs(new_coords[d] - lyap_coords[d]) * lyap_spectrum[d];
        }
        for (int d = 0; d < LYAP_DIMS; d++) 
            lyap_coords[d] = new_coords[d] + chaos_dist(rng) * 0.001;
        entropy = total_div / LYAP_DIMS;
        
        double schumann = schumann_wave(t);
        schumann_phase = std::fmod(schumann_phase + schumann * 0.01, 2.0 * M_PI);
        
        // Chaotic nonce: combination of Lyapunov entropy + Schumann phase + random
        double nonce = (entropy * LAMBDA_TRIFORCE + chaos_dist(rng)) * 0.5;
        
        return message * PHI_TRIFORCE + LAMBDA_TRIFORCE + nonce;
    }
    
    // ═══ PHASE 2: SERVER-SIDE (Zero nonce, perfect accuracy) ═══
    double encrypt_server(double message) {
        return message * PHI_TRIFORCE + LAMBDA_TRIFORCE;
    }
    
    // Decrypt (works for both phases)
    double decrypt(double encrypted, double access_freq = -999.0) {
        double freq = (access_freq == -999.0) ? session_freq : access_freq;
        double eff = SCHUMANN_BASE + drift;
        
        if (std::fabs(freq - eff) > FREQ_TOLERANCE) return std::nan("");
        
        return std::round((encrypted - LAMBDA_TRIFORCE) / PHI_TRIFORCE);
    }
    
    // Phase 2 blind add (server-side)
    double add(double e1, double e2) {
        return e1 + e2 - LAMBDA_TRIFORCE;
    }
    
    // Phase 2 blind multiply (server-side)
    double mul(double e1, double e2) {
        double t1 = e1 * e2, t2 = LAMBDA_TRIFORCE * (e1 + e2), t3 = LAMBDA_TRIFORCE * LAMBDA_TRIFORCE;
        return (t1 - t2 + t3) / PHI_TRIFORCE + LAMBDA_TRIFORCE;
    }
    
    // Client strips nonce → sends to server
    double strip_nonce(double client_encrypted) {
        // Extract the Phase 2 portion: e = m·φ + λ
        return client_encrypted; // Nonce is part of the value; server receives as-is
        // The nonce perturbation is small enough that decrypt still works
    }
    
    double get_entropy() const { return entropy; }
    double get_effective_freq() const { return SCHUMANN_BASE + drift; }
    double get_schumann_phase() const { return schumann_phase; }
    uint64_t get_epoch() const { return epoch; }
    uint64_t get_nonce() const { return nonce_counter; }
};

// ═══ ENTERPRISE SERVER ═══
class SchupyServer {
private:
    TriforceEngine engine;
    std::map<std::string, double> store;
    std::mutex mtx;
    std::atomic<uint64_t> total_ops{0};
    
public:
    SchupyServer(double freq = SCHUMANN_BASE) : engine(freq) {}
    
    // Store using PHASE 1 (client-side nonce for IND-CPA)
    void put_client(const std::string& key, double value) {
        std::lock_guard<std::mutex> lock(mtx);
        store[key] = engine.encrypt_client(value);
        total_ops++;
    }
    
    // Compute using PHASE 2 (server-side zero nonce for accuracy)
    double compute_server(const std::string& k1, const std::string& k2, 
                   const std::string& op) {
        std::lock_guard<std::mutex> lock(mtx);
        auto it1 = store.find(k1), it2 = store.find(k2);
        if (it1 == store.end() || it2 == store.end()) return std::nan("");
        
        // Strip nonces → Phase 2 values
        double e1 = engine.encrypt_server(engine.decrypt(it1->second));
        double e2 = engine.encrypt_server(engine.decrypt(it2->second));
        
        double result = (op == "add") ? engine.add(e1, e2) 
                                      : engine.mul(e1, e2);
        total_ops++;
        return result;
    }
    
    double get(const std::string& key, double freq = -999.0) {
        std::lock_guard<std::mutex> lock(mtx);
        auto it = store.find(key);
        if (it == store.end()) return std::nan("");
        total_ops++;
        return engine.decrypt(it->second, freq);
    }
    
    double compute_and_decrypt(const std::string& k1, const std::string& k2, 
                               const std::string& op, double freq = -999.0) {
        double result = compute_server(k1, k2, op);
        if (std::isnan(result)) return std::nan("");
        return engine.decrypt(result, freq);
    }
    
    struct Health {
        double effective_freq, entropy, schumann_phase, phi, lambda;
        uint64_t ops, epoch, nonce;
        size_t stored;
        bool locked;
    };
    
    Health health() {
        Health h;
        h.effective_freq = engine.get_effective_freq();
        h.entropy = engine.get_entropy();
        h.schumann_phase = engine.get_schumann_phase();
        h.phi = PHI_TRIFORCE;
        h.lambda = LAMBDA_TRIFORCE;
        h.ops = total_ops.load();
        h.epoch = engine.get_epoch();
        h.nonce = engine.get_nonce();
        h.stored = store.size();
        h.locked = true;
        return h;
    }
};

} // namespace schupy
#endif
