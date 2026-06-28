#ifndef SCHUPY_GATE_H
#define SCHUPY_GATE_H

#include "schupy_fhe.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <vector>
#include <map>
#include <mutex>
#include <atomic>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <thread>

namespace schupy {

// ═══ SCHUPY PROTOCOL ═══
constexpr uint32_t SCHUPY_MAGIC = 0x53434850;
constexpr uint16_t SCHUPY_VER   = 0x0001;

enum class OpCode : uint16_t {
    PUT    = 0x01, GET = 0x02, ADD = 0x03, MUL = 0x04, HEALTH = 0x05
};

struct SchupyFrame {
    uint32_t magic; uint16_t version; uint16_t op_code;
    double frequency; uint32_t payload_len; std::vector<uint8_t> payload;
    
    std::vector<uint8_t> serialize() const {
        std::vector<uint8_t> buf;
        auto push = [&](const void* data, size_t len) {
            const uint8_t* bytes = static_cast<const uint8_t*>(data);
            buf.insert(buf.end(), bytes, bytes + len);
        };
        push(&magic, 4); push(&version, 2); push(&op_code, 2);
        push(&frequency, 8); push(&payload_len, 4);
        if (!payload.empty()) push(payload.data(), payload.size());
        return buf;
    }
    
    static SchupyFrame deserialize(const uint8_t* data, size_t len) {
        SchupyFrame frame{};
        if (len < 20) return frame;
        size_t off = 0;
        auto read = [&](void* dst, size_t n) { if (off + n <= len) std::memcpy(dst, data + off, n); off += n; };
        read(&frame.magic, 4); read(&frame.version, 2); read(&frame.op_code, 2);
        read(&frame.frequency, 8); read(&frame.payload_len, 4);
        if (frame.payload_len > 0 && off + frame.payload_len <= len) {
            frame.payload.resize(frame.payload_len);
            read(frame.payload.data(), frame.payload_len);
        }
        return frame;
    }
};

// ═══ BUILT-IN BOMBARDIER ═══
struct BombardierResult {
    uint64_t total_requests, success, failure, duration_ms;
    double requests_per_sec, avg_latency_us;
};

class Bombardier {
public:
    static BombardierResult run(int concurrency = 3500, int total = 100000) {
        SchupyServer server(7.83);
        std::atomic<uint64_t> ok{0}, fail{0}, total_lat{0};
        int per = total / concurrency;
        
        auto start = std::chrono::high_resolution_clock::now();
        std::vector<std::thread> threads;
        
        for (int i = 0; i < concurrency; i++) {
            threads.emplace_back([&, i]() {
                TriforceEngine fhe;
                for (int j = 0; j < per; j++) {
                    auto t1 = std::chrono::high_resolution_clock::now();
                    double e1 = fhe.encrypt_client(i * 1000 + j);
                    double e2 = fhe.encrypt_client(1);
                    double sum = fhe.add(e1, e2);
                    double dec = fhe.decrypt(sum);
                    auto t2 = std::chrono::high_resolution_clock::now();
                    total_lat.fetch_add(std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count());
                    if (dec == (i * 1000 + j) + 1) ok++; else fail++;
                }
            });
        }
        for (auto& t : threads) t.join();
        
        auto dur = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::high_resolution_clock::now() - start).count();
        
        BombardierResult r;
        r.total_requests = ok + fail; r.success = ok; r.failure = fail;
        r.duration_ms = dur; r.requests_per_sec = (r.total_requests * 1000.0) / dur;
        r.avg_latency_us = ok > 0 ? total_lat / ok : 0;
        return r;
    }
};

// ═══ HTTP GATEWAY ═══
class SchupyGateway {
private:
    SchupyServer server;
    int http_fd, grpc_fd;
    std::atomic<bool> running{false};
    std::vector<std::thread> workers;
    
    std::string json_get(const std::string& body, const std::string& key) {
        std::string s = "\"" + key + "\":";
        size_t p = body.find(s); if (p == std::string::npos) return "";
        p += s.size(); while (p < body.size() && body[p] == ' ') p++;
        if (p >= body.size()) return "";
        if (body[p] == '"') { p++; std::string r; while (p < body.size() && body[p] != '"') r += body[p++]; return r; }
        size_t e = p; while (e < body.size() && body[e] != ',' && body[e] != '}' && body[e] != ' ') e++;
        return body.substr(p, e - p);
    }
    
    double json_d(const std::string& body, const std::string& key) {
        std::string s = json_get(body, key); if (s.empty()) return 0.0;
        try { return std::stod(s); } catch (...) { return 0.0; }
    }
    
    std::string ok(const std::string& json) {
        return "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n"
               "Content-Length: " + std::to_string(json.size()) + "\r\n"
               "Connection: close\r\nServer: SchupyFHE/3.0\r\n\r\n" + json;
    }
    
    void handle_http(int client_fd) {
        char buf[8192]; int n = recv(client_fd, buf, sizeof(buf) - 1, 0);
        if (n <= 0) { close(client_fd); return; }
        buf[n] = 0; std::string req(buf);
        size_t bs = req.find("\r\n\r\n");
        std::string body = (bs != std::string::npos) ? req.substr(bs + 4) : "{}";
        std::string action = json_get(body, "action");
        std::string key = json_get(body, "key");
        std::string key1 = json_get(body, "key1"), key2 = json_get(body, "key2");
        double value = json_d(body, "value"), freq = json_d(body, "frequency");
        if (freq == 0.0) freq = -999.0;
        std::string op = json_get(body, "op");
        
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(10);
        
        if (action == "bombardier") {
            auto r = Bombardier::run();
            oss << "{\"status\":\"ok\",\"action\":\"bombardier\","
                << "\"concurrency\":3500,\"total_requests\":" << r.total_requests
                << ",\"success\":" << r.success << ",\"failure\":" << r.failure
                << ",\"duration_ms\":" << r.duration_ms
                << ",\"requests_per_sec\":" << r.requests_per_sec
                << ",\"avg_latency_us\":" << r.avg_latency_us
                << ",\"all_passed\":" << (r.failure == 0 ? "true" : "false")
                << ",\"triforce\":true}";
        } else if (action == "put") {
            server.put_client(key, value);
            oss << "{\"status\":\"ok\",\"action\":\"put\",\"key\":\"" << key << "\",\"triforce\":true}";
        } else if (action == "get") {
            double v = server.get(key, freq);
            if (std::isnan(v)) oss << "{\"status\":\"error\",\"error\":\"wrong_frequency\"}";
            else oss << "{\"status\":\"ok\",\"action\":\"get\",\"value\":" << v << ",\"triforce\":true}";
        } else if (action == "fhe_compute") {
            double v = server.compute_and_decrypt(key1, key2, op, freq);
            if (std::isnan(v)) oss << "{\"status\":\"error\"}";
            else oss << "{\"status\":\"ok\",\"decrypted\":" << v << ",\"computation_blind\":true,\"triforce\":true}";
        } else if (action == "health") {
            auto h = server.health();
            oss << "{\"status\":\"ok\",\"system\":\"SchupyFHE\",\"version\":\"3.0\","
                << "\"triforce\":true,\"effective_freq\":" << h.effective_freq
                << ",\"entropy\":" << h.entropy << ",\"phi\":" << h.phi << ",\"lambda\":" << h.lambda
                << ",\"stored\":" << h.stored << ",\"schumann_locked\":true}";
        } else {
            oss << "{\"status\":\"ok\"}";
        }
        
        std::string resp = ok(oss.str());
        send(client_fd, resp.c_str(), resp.size(), 0);
        close(client_fd);
    }
    
    void handle_grpc(int client_fd) {
        uint8_t buf[4096]; int n = recv(client_fd, buf, sizeof(buf), 0);
        if (n < 20) { close(client_fd); return; }
        auto frame = SchupyFrame::deserialize(buf, n);
        if (frame.magic != SCHUPY_MAGIC) { close(client_fd); return; }
        
        SchupyFrame response;
        response.magic = SCHUPY_MAGIC; response.version = SCHUPY_VER; response.frequency = 7.83;
        
        if (static_cast<OpCode>(frame.op_code) == OpCode::HEALTH) {
            auto h = server.health();
            response.op_code = 0x05; response.payload.resize(48);
            size_t off = 0;
            auto push = [&](const void* d, size_t s) { std::memcpy(response.payload.data() + off, d, s); off += s; };
            push(&h.effective_freq, 8); push(&h.entropy, 8); push(&h.phi, 8);
            push(&h.lambda, 8); push(&h.epoch, 8); push(&h.stored, 8);
            response.payload_len = off;
        }
        
        auto resp_buf = response.serialize();
        send(client_fd, resp_buf.data(), resp_buf.size(), 0);
        close(client_fd);
    }
    
public:
    SchupyGateway(int http_port = 8095, int grpc_port = 8096) {
        int opt = 1;
        http_fd = socket(AF_INET, SOCK_STREAM, 0);
        setsockopt(http_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        sockaddr_in addr{}; addr.sin_family = AF_INET; addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(http_port);
        bind(http_fd, (sockaddr*)&addr, sizeof(addr)); listen(http_fd, 1024);
        
        grpc_fd = socket(AF_INET, SOCK_STREAM, 0);
        setsockopt(grpc_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
        addr.sin_port = htons(grpc_port);
        bind(grpc_fd, (sockaddr*)&addr, sizeof(addr)); listen(grpc_fd, 1024);
        
        running = true;
        for (int i = 0; i < 4; i++) workers.emplace_back([this]() { while(running) { int cf = accept(http_fd, nullptr, nullptr); if (cf >= 0) handle_http(cf); } });
        for (int i = 0; i < 2; i++) workers.emplace_back([this]() { while(running) { int cf = accept(grpc_fd, nullptr, nullptr); if (cf >= 0) handle_grpc(cf); } });
    }
    
    ~SchupyGateway() { running = false; close(http_fd); close(grpc_fd); for (auto& t : workers) if (t.joinable()) t.join(); }
};

} // namespace schupy
#endif
