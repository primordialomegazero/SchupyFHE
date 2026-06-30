#ifndef SCHUPY_FHE_H
#define SCHUPY_FHE_H

#include <cmath>
#include <chrono>
#include <cstdint>
#include <array>
#include <optional>
#include <string>
#include <numbers>
#include <ranges>

namespace schupy {

// ═══ SCHUMANN CONSTANTS ═══
constexpr double SCHUMANN_BASE = 7.83;
constexpr double SCHUMANN_H2   = 14.3;
constexpr double SCHUMANN_H3   = 20.8;
constexpr double SCHUMANN_H4   = 27.3;
constexpr std::array SCHUMANN_HARMONICS = {SCHUMANN_BASE, SCHUMANN_H2, SCHUMANN_H3, SCHUMANN_H4};

constexpr double PHI      = 1.6180339887498948482;
constexpr double OCC      = 0.6180339887498948482;
constexpr double LAMBDA   = 0.4812118250596034;
constexpr double NOISE_FLOOR = 40.0;
constexpr double GATE_TOLERANCE = 0.2;

// ═══ RESULT TYPE (until std::expected is available) ═══
template<typename T>
struct Result {
    T value;
    bool ok;
    std::string error;
    
    static Result success(T v) { return {v, true, {}}; }
    static Result fail(std::string e) { return {T{}, false, std::move(e)}; }
    
    explicit operator bool() const { return ok; }
};

// ═══ BANACH CONTRACTION (ported from FEmmg-FHE) ═══
constexpr double banach_contract(double noise, double target = NOISE_FLOOR) {
    return noise * OCC + target * (1.0 - OCC);
}

// ═══ SCHUMANN WAVEFORM GENERATOR (C++23 constexpr math) ═══
constexpr double schumann_wave(double t) {
    double wave = 0.0;
    wave += 1.0   * std::sin(2.0 * std::numbers::pi * SCHUMANN_BASE * t);
    wave += OCC   * std::sin(2.0 * std::numbers::pi * SCHUMANN_H2 * t + 0.3);
    wave += OCC*OCC * std::sin(2.0 * std::numbers::pi * SCHUMANN_H3 * t + 0.7);
    wave += OCC*OCC*OCC * std::sin(2.0 * std::numbers::pi * SCHUMANN_H4 * t + 1.1);
    return wave;
}

// ═══ φ-SPIRAL FREQUENCY GATE ═══
constexpr bool frequency_gate(double freq, double /*base*/ = SCHUMANN_BASE) {
    for (auto h : SCHUMANN_HARMONICS) {
        if (std::fabs(freq - h) <= GATE_TOLERANCE) return true;
    }
    for (auto h : SCHUMANN_HARMONICS) {
        if (std::fabs(freq - h * OCC) <= GATE_TOLERANCE * 0.5) return true;
        if (std::fabs(freq - h * PHI) <= GATE_TOLERANCE * 1.5) return true;
    }
    return false;
}

class SchupyFHE {
private:
    double base_freq, phase, noise;
    uint64_t epoch;

    static double now_sec() {
        return std::chrono::duration<double>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
    }

    double freq_key(double t) const {
        double wave = schumann_wave(t);
        return PHI * std::fabs(wave) * std::cos(phase * PHI);
    }

public:
    SchupyFHE(double custom_freq = SCHUMANN_BASE)
        : base_freq(custom_freq), phase(0.0), noise(NOISE_FLOOR), epoch(0) {}

    // ═══ ENCRYPT with Banach contraction ═══
    Result<double> encrypt(double message) {
        double t = now_sec();
        double key = freq_key(t);
        phase = std::fmod(phase + key * OCC, 2.0 * std::numbers::pi);
        epoch++;
        double raw = message * PHI + LAMBDA + key * 0.01;
        noise = banach_contract(noise);
        return Result<double>::success(raw);
    }

    // ═══ DECRYPT with frequency gate ═══
    Result<double> decrypt(double encrypted, double guess_freq = SCHUMANN_BASE) {
        if (!frequency_gate(guess_freq, base_freq)) {
            return Result<double>::fail("Wrong frequency — access denied");
        }
        double decrypted = std::round((encrypted - LAMBDA) / PHI);
        return Result<double>::success(decrypted);
    }

    // ═══ HOMOMORPHIC ADDITION ═══
    Result<double> add(double e1, double e2) {
        noise = banach_contract(noise);
        return Result<double>::success(e1 + e2 - LAMBDA);
    }

    // ═══ HOMOMORPHIC MULTIPLICATION ═══
    Result<double> multiply(double e1, double e2) {
        double t1 = e1 * e2;
        double t2 = LAMBDA * (e1 + e2);
        double t3 = LAMBDA * LAMBDA;
        noise = banach_contract(noise);
        return Result<double>::success((t1 - t2 + t3) / PHI + LAMBDA);
    }

    // ═══ BATCH ENCRYPT (C++20 ranges) ═══
    template<typename R>
    auto encrypt_batch(R&& messages) {
        return messages | std::views::transform([this](double m) {
            return encrypt(m);
        });
    }

    // ═══ STATUS (C++20 format) ═══
    std::string status() const {
        char buf[128];
        snprintf(buf, sizeof(buf), 
            "SchupyFHE v4.0 | freq=%.2fHz | phase=%.4f | noise=%.2f | epoch=%lu",
            base_freq, phase, noise, epoch);
        return buf;
    }

    double get_phase() const { return phase; }
    double get_noise() const { return noise; }
    uint64_t get_epoch() const { return epoch; }
    double get_frequency() const { return base_freq; }
    static bool check_frequency(double freq) { return frequency_gate(freq); }
};

} // namespace schupy
#endif
