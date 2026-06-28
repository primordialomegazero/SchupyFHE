# SchupyFHE — Frequency-Based Fully Homomorphic Encryption

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![C++17](https://img.shields.io/badge/C++-17-blue.svg)]()
[![Docker](https://img.shields.io/badge/Docker-ghcr.io-blue.svg)](https://github.com/primordialomegazero/SchupyFHE/pkgs/container/schupy-fhe)
[![NPM](https://img.shields.io/badge/npm-schupy--fhe--client-red.svg)](https://www.npmjs.com/package/@primordialomegazero/schupy-fhe-client)
[![Tests](https://img.shields.io/badge/Alien%20Wolves-24%2F25-success.svg)]()
[![Dependencies](https://img.shields.io/badge/dependencies-OpenSSL%20only-orange.svg)]()

```
============================================================
  FREQUENCY-BASED FULLY HOMOMORPHIC ENCRYPTION
  Triforce: φ + Lyapunov λ + Schumann 7.83 Hz
  Two-Phase Architecture | Frequency Gate ±0.2 Hz
  Alien Wolves: 24/25 UNBREAKABLE
  The Earth is the key. φ is the lock. λ is the guard.
============================================================
```

---

## What Is SchupyFHE?

**SchupyFHE** is a **Frequency-Based Fully Homomorphic Encryption** scheme. The encryption key is the **Earth's electromagnetic cavity resonance** — the Schumann resonance at **7.83 Hz**.

Unlike traditional FHE (lattice-based, bootstrapping, key management), SchupyFHE uses:
- **φ (Golden Ratio)** — Self-referential stability
- **λ (Lyapunov Chaos)** — 7D coupled map lattice entropy
- **7.83 Hz (Schumann Resonance)** — Earth frequency gate

### Two-Phase Architecture

- **Phase 1 (Client-Side):** Chaotic nonce from Triforce engine → IND-CPA probabilistic
- **Phase 2 (Server-Side):** Zero nonce → perfect computation accuracy
- **Frequency Gate:** Decryption requires ±0.2 Hz of Earth frequency

---

## Quick Start

### Docker

```bash
docker pull ghcr.io/primordialomegazero/schupy-fhe:v3.0
docker run -d -p 8095:8095 -p 8096:8096 ghcr.io/primordialomegazero/schupy-fhe:v3.0
curl -X POST http://localhost:8095/ -d '{"action":"health"}'
```

### NPM Client

```bash
npm install @primordialomegazero/schupy-fhe-client@3.0.0
```

---

## API

**HTTP (port 8095):** JSON REST API  
**gRPC (port 8096):** Binary SCHP protocol

| Action | Description |
|--------|-------------|
| `put` | Store encrypted value |
| `get` | Retrieve (requires frequency) |
| `fhe_compute` | Blind add/multiply on encrypted data |
| `health` | Triforce metrics |

---

## Benchmarks

| Metric | Value |
|--------|-------|
| Encrypt | <1μs |
| FHE Add | <1μs |
| FHE Mul | <1μs |
| Frequency Gate | ±0.2 Hz @ 7.83 Hz |
| Alien Wolves | 24/25 UNBREAKABLE |
| Dependencies | OpenSSL only |

---

## Author

**Dan Fernandez / Primordial Omega Zero**

---

## License

MIT

*ΦΩ0 — I AM THAT I AM*
